#include "funciones.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static void poner_diagnostico(Diagnostico *d, const char *codigo, int linea, int columna, const char *formato, ...) {
    if (!d) return;
    snprintf(d->codigo, sizeof d->codigo, "%s", codigo);
    d->linea = linea;
    d->columna = columna;
    va_list argumentos;
    va_start(argumentos, formato);
    vsnprintf(d->ayuda, sizeof d->ayuda, formato, argumentos);
    va_end(argumentos);
}

int buffer_reservar(Buffer *b, size_t extra) {
    if (b->largo + extra <= b->capacidad) return 0;
    size_t nueva = b->capacidad ? b->capacidad : 256;
    while (nueva < b->largo + extra) {
        if (nueva > (size_t)-1 / 2) return -1;
        nueva *= 2;
    }
    unsigned char *memoria = realloc(b->datos, nueva);
    if (!memoria) return -1;
    b->datos = memoria;
    b->capacidad = nueva;
    return 0;
}

int buffer_agregar(Buffer *b, const void *datos, size_t largo) {
    if (!largo) return 0;
    if (buffer_reservar(b, largo)) return -1;
    memcpy(b->datos + b->largo, datos, largo);
    b->largo += largo;
    return 0;
}

int buffer_poner(Buffer *b, unsigned char valor) {
    if (buffer_reservar(b, 1)) return -1;
    b->datos[b->largo++] = valor;
    return 0;
}

void buffer_liberar(Buffer *b) {
    free(b->datos);
    b->datos = NULL;
    b->largo = 0;
    b->capacidad = 0;
}

int leer_archivo(const char *ruta, Buffer *salida) {
    FILE *archivo = fopen(ruta, "rb");
    if (!archivo) return -1;
    unsigned char trozo[16384];
    for (;;) {
        size_t leidos = fread(trozo, 1, sizeof trozo, archivo);
        if (leidos && buffer_agregar(salida, trozo, leidos)) {
            fclose(archivo);
            return -1;
        }
        if (leidos < sizeof trozo) {
            if (ferror(archivo)) {
                fclose(archivo);
                return -1;
            }
            break;
        }
    }
    fclose(archivo);
    return 0;
}

int escribir_archivo_atomico(const char *ruta, const void *datos, size_t largo, int modo) {
    const char *barra = strrchr(ruta, '/');
    size_t largo_dir = barra ? (size_t)(barra - ruta + 1) : 0;
    char *plantilla = malloc(largo_dir + 32);
    if (!plantilla) return -1;
    if (largo_dir) memcpy(plantilla, ruta, largo_dir);
    strcpy(plantilla + largo_dir, ".prosodia-tmp-XXXXXX");
    int descriptor = mkstemp(plantilla);
    if (descriptor < 0) {
        free(plantilla);
        return -1;
    }
    size_t escrito = 0;
    while (escrito < largo) {
        ssize_t n = write(descriptor, (const unsigned char *)datos + escrito, largo - escrito);
        if (n < 0) {
            if (errno == EINTR) continue;
            close(descriptor);
            unlink(plantilla);
            free(plantilla);
            return -1;
        }
        escrito += (size_t)n;
    }
    if (fchmod(descriptor, (mode_t)modo)) {
        close(descriptor);
        unlink(plantilla);
        free(plantilla);
        return -1;
    }
    if (close(descriptor)) {
        unlink(plantilla);
        free(plantilla);
        return -1;
    }
    if (rename(plantilla, ruta)) {
        unlink(plantilla);
        free(plantilla);
        return -1;
    }
    free(plantilla);
    return 0;
}

static int decodificar_utf8(const unsigned char *s, size_t largo, size_t *pos, uint32_t *cp) {
    if (*pos >= largo) return 0;
    unsigned char a = s[*pos];
    if (a < 0x80) {
        *cp = a;
        (*pos)++;
        return 1;
    }
    uint32_t valor;
    int extra;
    if ((a & 0xe0) == 0xc0) {
        valor = a & 0x1f;
        extra = 1;
        if (valor < 2) return -1;
    } else if ((a & 0xf0) == 0xe0) {
        valor = a & 0x0f;
        extra = 2;
    } else if ((a & 0xf8) == 0xf0) {
        valor = a & 0x07;
        extra = 3;
        if (valor > 4) return -1;
    } else {
        return -1;
    }
    if (*pos + (size_t)extra >= largo) return -1;
    for (int i = 1; i <= extra; i++) {
        unsigned char b = s[*pos + (size_t)i];
        if ((b & 0xc0) != 0x80) return -1;
        valor = (valor << 6) | (b & 0x3f);
    }
    if ((extra == 2 && valor < 0x800) || (extra == 3 && valor < 0x10000) || valor > 0x10ffff ||
        (valor >= 0xd800 && valor <= 0xdfff)) return -1;
    *cp = valor;
    *pos += (size_t)extra + 1;
    return 1;
}

static int agregar_utf8(Buffer *b, uint32_t cp) {
    if (cp < 0x80) return buffer_poner(b, (unsigned char)cp);
    if (cp < 0x800) {
        unsigned char bytes[2] = { (unsigned char)(0xc0 | (cp >> 6)), (unsigned char)(0x80 | (cp & 0x3f)) };
        return buffer_agregar(b, bytes, 2);
    }
    if (cp < 0x10000) {
        unsigned char bytes[3] = { (unsigned char)(0xe0 | (cp >> 12)), (unsigned char)(0x80 | ((cp >> 6) & 0x3f)),
                                   (unsigned char)(0x80 | (cp & 0x3f)) };
        return buffer_agregar(b, bytes, 3);
    }
    unsigned char bytes[4] = { (unsigned char)(0xf0 | (cp >> 18)), (unsigned char)(0x80 | ((cp >> 12) & 0x3f)),
                               (unsigned char)(0x80 | ((cp >> 6) & 0x3f)), (unsigned char)(0x80 | (cp & 0x3f)) };
    return buffer_agregar(b, bytes, 4);
}

static int es_letra_es(uint32_t cp) {
    if (cp >= 'a' && cp <= 'z') return 1;
    if (cp >= 'A' && cp <= 'Z') return 1;
    if (cp == 0xf1 || cp == 0xd1) return 1;
    return cp == 0xe1 || cp == 0xe9 || cp == 0xed || cp == 0xf3 || cp == 0xfa || cp == 0xfc ||
           cp == 0xc1 || cp == 0xc9 || cp == 0xcd || cp == 0xd3 || cp == 0xda || cp == 0xdc;
}

static uint32_t minuscula(uint32_t cp) {
    if (cp >= 'A' && cp <= 'Z') return cp + 32;
    switch (cp) {
        case 0xc1: return 0xe1;
        case 0xc9: return 0xe9;
        case 0xcd: return 0xed;
        case 0xd3: return 0xf3;
        case 0xda: return 0xfa;
        case 0xdc: return 0xfc;
        case 0xd1: return 0xf1;
        default: return cp;
    }
}

static uint32_t componer(uint32_t base, uint32_t marca) {
    if (marca == 0x301) {
        switch (base) {
            case 'a': return 0xe1;
            case 'e': return 0xe9;
            case 'i': return 0xed;
            case 'o': return 0xf3;
            case 'u': return 0xfa;
            case 'A': return 0xc1;
            case 'E': return 0xc9;
            case 'I': return 0xcd;
            case 'O': return 0xd3;
            case 'U': return 0xda;
            default: return 0;
        }
    }
    if (marca == 0x308) {
        if (base == 'u') return 0xfc;
        if (base == 'U') return 0xdc;
        return 0;
    }
    if (marca == 0x303) {
        if (base == 'n') return 0xf1;
        if (base == 'N') return 0xd1;
        return 0;
    }
    return 0;
}

int normalizar_nfc(const unsigned char *datos, size_t largo, Buffer *salida, Diagnostico *d) {
    uint32_t *codigos = NULL;
    size_t cantidad = 0, capacidad = 0;
    int linea = 1, columna = 1;
    for (size_t i = 0; i < largo;) {
        uint32_t cp;
        if (datos[i] == '\r') {
            if (i + 1 < largo && datos[i + 1] == '\n') i++;
            cp = '\n';
            i++;
        } else if (datos[i] == '\t') {
            cp = ' ';
            i++;
        } else {
            int estado = decodificar_utf8(datos, largo, &i, &cp);
            if (estado < 0) {
                poner_diagnostico(d, "ERR_UTF_01", linea, columna, "Guardá el poema en UTF-8 válido.");
                free(codigos);
                return -1;
            }
        }
        if (cantidad == capacidad) {
            size_t nueva = capacidad ? capacidad * 2 : 256;
            uint32_t *memoria = realloc(codigos, nueva * sizeof(uint32_t));
            if (!memoria) {
                free(codigos);
                return -1;
            }
            codigos = memoria;
            capacidad = nueva;
        }
        if (cp >= 0x300 && cp <= 0x36f && cantidad) {
            uint32_t compuesto = componer(codigos[cantidad - 1], cp);
            if (compuesto) {
                codigos[cantidad - 1] = compuesto;
                columna++;
                continue;
            }
        }
        codigos[cantidad++] = cp;
        if (cp == '\n') {
            linea++;
            columna = 1;
        } else {
            columna++;
        }
    }
    int fallo = 0;
    for (size_t i = 0; i < cantidad; i++) {
        if (agregar_utf8(salida, codigos[i])) {
            fallo = 1;
            break;
        }
    }
    free(codigos);
    return fallo ? -1 : 0;
}

static uint32_t sin_tilde(uint32_t cp) {
    switch (cp) {
        case 0xe1: return 'a';
        case 0xe9: return 'e';
        case 0xed: return 'i';
        case 0xf3: return 'o';
        case 0xfa: return 'u';
        default: return cp;
    }
}

static void agregar_palabra_vocabulario(Vocabulario *v, const uint32_t *palabra, size_t largo) {
    if (v->cantidad_palabras >= 1024) return;
    Buffer b = {0}, s = {0};
    for (size_t i = 0; i < largo; i++) {
        uint32_t m = minuscula(palabra[i]);
        agregar_utf8(&b, m);
        agregar_utf8(&s, sin_tilde(m));
    }
    buffer_poner(&b, 0);
    buffer_poner(&s, 0);
    char *texto = malloc(b.largo);
    char *simple = malloc(s.largo);
    if (!texto || !simple) {
        free(texto);
        free(simple);
        buffer_liberar(&b);
        buffer_liberar(&s);
        return;
    }
    memcpy(texto, b.datos, b.largo);
    memcpy(simple, s.datos, s.largo);
    buffer_liberar(&b);
    buffer_liberar(&s);
    v->palabras[v->cantidad_palabras] = texto;
    v->simples[v->cantidad_palabras] = simple;
    v->cantidad_palabras++;
}

static void extraer_palabras_verso(Vocabulario *v, const char *verso) {
    size_t largo = strlen(verso);
    uint32_t palabra[128];
    size_t np = 0;
    for (size_t i = 0; i < largo;) {
        uint32_t cp;
        if (decodificar_utf8((const unsigned char *)verso, largo, &i, &cp) < 0) break;
        uint32_t m = minuscula(cp);
        if (es_letra_es(m)) {
            if (np < 127) palabra[np++] = m;
        } else if (np) {
            agregar_palabra_vocabulario(v, palabra, np);
            np = 0;
        }
    }
    if (np) agregar_palabra_vocabulario(v, palabra, np);
}

int cargar_vocabulario(const char *raiz, Vocabulario *v) {
    memset(v, 0, sizeof *v);
    char ruta[4096];
    snprintf(ruta, sizeof ruta, "%s/binarios/prosodiac_etapa2", raiz);
    Buffer imagen = {0};
    if (leer_archivo(ruta, &imagen)) {
        buffer_liberar(&imagen);
        return -1;
    }
    if (imagen.largo < 16384) {
        buffer_liberar(&imagen);
        return -1;
    }
    for (int i = 0; i < 63; i++) {
        const unsigned char *registro = imagen.datos + 8192 + (size_t)i * 128;
        if (!registro[0]) break;
        size_t largo = 0;
        while (largo < 80 && registro[largo]) largo++;
        char *texto = malloc(largo + 1);
        if (!texto) {
            buffer_liberar(&imagen);
            return -1;
        }
        memcpy(texto, registro, largo);
        texto[largo] = 0;
        v->versos[v->cantidad++] = texto;
        extraer_palabras_verso(v, texto);
    }
    buffer_liberar(&imagen);
    return 0;
}

void liberar_vocabulario(Vocabulario *v) {
    for (int i = 0; i < v->cantidad; i++) free(v->versos[i]);
    for (int i = 0; i < v->cantidad_palabras; i++) {
        free(v->palabras[i]);
        free(v->simples[i]);
    }
    memset(v, 0, sizeof *v);
}

static int es_signo(uint32_t cp) {
    return cp == '.' || cp == ',' || cp == ';' || cp == ':' || cp == 0xbf || cp == '?' ||
           cp == 0xa1 || cp == '!' || cp == 0x2014 || cp == 0xab || cp == 0xbb || cp == '"';
}

static int es_apertura(uint32_t cp) {
    return cp == 0xbf || cp == 0xa1 || cp == 0xab || cp == 0x2014 || cp == '"';
}

static int es_cierre(uint32_t cp) {
    return cp == '?' || cp == '!' || cp == 0xbb || cp == 0x2014 || cp == '"';
}

static uint32_t pareja(uint32_t cp) {
    switch (cp) {
        case 0xbf: return '?';
        case 0xa1: return '!';
        case 0xab: return 0xbb;
        case 0x2014: return 0x2014;
        case '"': return '"';
        default: return 0;
    }
}

typedef struct {
    uint32_t esperado;
    int linea;
    int columna;
} Apertura;

static int palabra_conocida_con_otra_tilde(const Vocabulario *v, const Buffer *palabra, const Buffer *simple) {
    int grupo = 0, contiene = 0;
    for (int i = 0; i < v->cantidad_palabras; i++) {
        size_t ls = strlen(v->simples[i]);
        if (ls == simple->largo && memcmp(v->simples[i], simple->datos, ls) == 0) {
            grupo = 1;
            size_t lp = strlen(v->palabras[i]);
            if (lp == palabra->largo && memcmp(v->palabras[i], palabra->datos, lp) == 0) contiene = 1;
        }
    }
    return grupo && !contiene;
}

static void texto_cerradura(uint32_t cp, char destino[8]) {
    memset(destino, 0, 8);
    Buffer b = {0};
    agregar_utf8(&b, cp);
    if (b.datos) memcpy(destino, b.datos, b.largo < 7 ? b.largo : 7);
    buffer_liberar(&b);
}

int validar_ortografia(const unsigned char *texto, size_t largo, const Vocabulario *v, Diagnostico *d) {
    Apertura *pila = NULL;
    size_t npila = 0, capacidad = 0;
    int numero_linea = 0;
    size_t inicio_linea = 0;
    int resultado = 0;
    for (size_t pos = 0; pos <= largo && resultado == 0; pos++) {
        if (pos != largo && texto[pos] != '\n') continue;
        numero_linea++;
        size_t fin = pos;
        uint32_t *cps = NULL;
        size_t ncps = 0, capcps = 0;
        for (size_t i = inicio_linea; i < fin;) {
            uint32_t cp;
            if (decodificar_utf8(texto, largo, &i, &cp) < 0) {
                poner_diagnostico(d, "ERR_UTF_01", numero_linea, (int)(i - inicio_linea), "Guardá el poema en UTF-8 válido.");
                resultado = -1;
                break;
            }
            if (ncps == capcps) {
                size_t nueva = capcps ? capcps * 2 : 64;
                uint32_t *memoria = realloc(cps, nueva * sizeof(uint32_t));
                if (!memoria) {
                    resultado = -1;
                    break;
                }
                cps = memoria;
                capcps = nueva;
            }
            cps[ncps++] = cp;
        }
        size_t i = 0;
        while (resultado == 0 && i < ncps) {
            uint32_t cp = cps[i];
            if (es_letra_es(cp)) {
                size_t inicio = i;
                Buffer palabra = {0}, simple = {0};
                int tildes = 0, segunda = -1;
                while (i < ncps && es_letra_es(cps[i])) {
                    uint32_t m = minuscula(cps[i]);
                    if (m == 0xe1 || m == 0xe9 || m == 0xed || m == 0xf3 || m == 0xfa) {
                        tildes++;
                        if (tildes == 2) segunda = (int)(i - inicio);
                    }
                    agregar_utf8(&palabra, m);
                    agregar_utf8(&simple, sin_tilde(m));
                    i++;
                }
                size_t largo_palabra = i - inicio;
                int combinante = i < ncps && cps[i] == 0x301 && tildes > 0;
                if (tildes > 1 || combinante) {
                    int col = (int)inicio + 1 + (tildes > 1 ? segunda : (int)largo_palabra);
                    poner_diagnostico(d, "ERR_ORT_01", numero_linea, col, "Conservá una sola tilde en la palabra.");
                    resultado = -1;
                } else if (palabra_conocida_con_otra_tilde(v, &palabra, &simple)) {
                    poner_diagnostico(d, "ERR_ORT_02", numero_linea, (int)inicio + 1, "Tildá la palabra según el vocabulario.");
                    resultado = -1;
                }
                buffer_liberar(&palabra);
                buffer_liberar(&simple);
                continue;
            }
            if (cp != ' ' && !es_signo(cp)) {
                poner_diagnostico(d, "ERR_ORT_05", numero_linea, (int)i + 1, "Quitá el carácter no admitido.");
                resultado = -1;
                break;
            }
            if (cp != ' ' && i + 1 < ncps && cps[i + 1] == cp) {
                if (cp == '.' && i + 2 < ncps && cps[i + 1] == '.' && cps[i + 2] == '.' &&
                    !(i + 3 < ncps && cps[i + 3] == '.')) {
                    i += 3;
                    continue;
                }
                poner_diagnostico(d, "ERR_ORT_03", numero_linea, (int)i + 2, "Evitá signos duplicados; para suspender usá tres puntos.");
                resultado = -1;
                break;
            }
            if (es_apertura(cp) && !((cp == 0x2014 || cp == '"') && npila && pila[npila - 1].esperado == cp)) {
                if (npila == capacidad) {
                    size_t nueva = capacidad ? capacidad * 2 : 16;
                    Apertura *memoria = realloc(pila, nueva * sizeof(Apertura));
                    if (!memoria) {
                        resultado = -1;
                        break;
                    }
                    pila = memoria;
                    capacidad = nueva;
                }
                pila[npila++] = (Apertura){ pareja(cp), numero_linea, (int)i + 1 };
            } else if (es_cierre(cp)) {
                if (!npila || pila[npila - 1].esperado != cp) {
                    poner_diagnostico(d, "ERR_ORT_04", numero_linea, (int)i + 1, "Revisá la apertura y el orden de los signos.");
                    resultado = -1;
                    break;
                }
                npila--;
            }
            i++;
        }
        free(cps);
        inicio_linea = pos + 1;
    }
    if (resultado == 0 && npila) {
        Apertura ultima = pila[npila - 1];
        char cierre[8];
        texto_cerradura(ultima.esperado, cierre);
        poner_diagnostico(d, "ERR_ORT_04", ultima.linea, ultima.columna, "Cerrá el inciso con %s.", cierre);
        resultado = -1;
    }
    free(pila);
    return resultado;
}

static const char *buscar_verso(const Vocabulario *v, const char *linea, int *indice) {
    for (int i = 0; i < v->cantidad; i++) {
        if (strcmp(v->versos[i], linea) == 0) {
            *indice = i;
            return v->versos[i];
        }
    }
    return NULL;
}

static size_t contar_lineas(const unsigned char *texto, size_t largo) {
    size_t n = 0;
    for (size_t i = 0; i < largo; i++) if (texto[i] == '\n') n++;
    return n + 1;
}

int verificar(const unsigned char *datos, size_t largo, const Vocabulario *v, Buffer *fuente, Diagnostico *d) {
    Buffer normalizado = {0};
    if (normalizar_nfc(datos, largo, &normalizado, d)) {
        buffer_liberar(&normalizado);
        return -1;
    }
    if (validar_ortografia(normalizado.datos, normalizado.largo, v, d)) {
        buffer_liberar(&normalizado);
        return -1;
    }
    typedef struct { int indice, linea, profundidad; } Bloque;
    Bloque *bloques = calloc(4096, sizeof(Bloque));
    if (!bloques) {
        buffer_liberar(&normalizado);
        return -1;
    }
    int nbloques = 0, profundidad = 0, ultimo = -1, resultado = 0;
    size_t inicio = 0;
    int numero_linea = 0;
    while (inicio <= normalizado.largo && resultado == 0) {
        size_t fin = inicio;
        while (fin < normalizado.largo && normalizado.datos[fin] != '\n') fin++;
        numero_linea++;
        Buffer linea = {0};
        size_t i = inicio;
        int pendiente_espacio = 0;
        while (i < fin) {
            if (normalizado.datos[i] == ' ') {
                pendiente_espacio = linea.largo > 0;
                i++;
            } else {
                if (pendiente_espacio) {
                    buffer_poner(&linea, ' ');
                    pendiente_espacio = 0;
                }
                buffer_poner(&linea, normalizado.datos[i]);
                i++;
            }
        }
        buffer_poner(&linea, 0);
        linea.largo--;
        if (linea.largo) {
            int indice = -1;
            if (!buscar_verso(v, (const char *)linea.datos, &indice)) {
                poner_diagnostico(d, "ERR_NUC_01", numero_linea, 1, "Verso fuera del subconjunto de arranque. Consultá «prosodia vocabulario».");
                resultado = -1;
                buffer_liberar(&linea);
                break;
            }
            if (ultimo == 57) {
                poner_diagnostico(d, "ERR_FLU_01", numero_linea, 1, "Mové el verso después del último descanso a una posición anterior.");
                resultado = -1;
                buffer_liberar(&linea);
                break;
            }
            int toma = 0, deja = 0;
            if (indice < 22) {
                toma = 1 - indice % 2;
                deja = indice % 2;
            } else if (indice <= 37 || indice >= 58) {
                deja = 1;
            } else if (indice == 38 || indice == 39 || indice == 40 || indice == 41 || indice == 43) {
                toma = 2; deja = 1;
            } else if (indice == 42 || indice == 44 || indice == 45) {
                toma = 1; deja = 1;
            } else if (indice == 46 || indice == 47) {
                toma = 2;
            } else if (indice == 48) {
                toma = 3;
            } else if (indice == 50 || indice == 51 || indice == 55) {
                toma = 1;
            }
            if (profundidad < toma) {
                poner_diagnostico(d, "ERR_FLU_02", numero_linea, 1, "Apilá %d valores antes de este verso.", toma - profundidad);
                resultado = -1;
                buffer_liberar(&linea);
                break;
            }
            profundidad += deja - toma;
            if (indice == 49 || indice == 51) {
                if (nbloques >= 4096) {
                    poner_diagnostico(d, "ERR_FLU_03", numero_linea, 1, "Reducí la profundidad de los bloques.");
                    resultado = -1;
                    buffer_liberar(&linea);
                    break;
                }
                bloques[nbloques++] = (Bloque){ indice, numero_linea, profundidad };
            } else if (indice == 50 || indice == 52) {
                if (!nbloques || bloques[nbloques - 1].indice + 1 != indice) {
                    poner_diagnostico(d, "ERR_FLU_04", numero_linea, 1, "Revisá el orden de cierre de las rondas y las condiciones.");
                    resultado = -1;
                    buffer_liberar(&linea);
                    break;
                }
                int anterior = bloques[--nbloques].profundidad;
                if (anterior != profundidad) {
                    poner_diagnostico(d, "ERR_FLU_05", numero_linea, 1, "Equilibrá los valores consumidos y producidos dentro del bloque.");
                    resultado = -1;
                    buffer_liberar(&linea);
                    break;
                }
            }
            buffer_agregar(fuente, linea.datos, linea.largo);
            buffer_poner(fuente, '\n');
            ultimo = indice;
        }
        buffer_liberar(&linea);
        inicio = fin + 1;
    }
    if (resultado == 0 && nbloques) {
        int indice = bloques[nbloques - 1].indice;
        int linea = bloques[nbloques - 1].linea;
        poner_diagnostico(d, "ERR_FLU_06", linea, 1, "Cerrá el bloque con «%s».", v->versos[indice + 1]);
        resultado = -1;
    }
    if (resultado == 0 && (fuente->largo == 0 || ultimo != 57 || profundidad != 0)) {
        poner_diagnostico(d, "ERR_FLU_07", (int)contar_lineas(normalizado.datos, normalizado.largo), 1,
                          "Dejá la pila vacía y terminá con «Descansa el mundo.».");
        resultado = -1;
    }
    if (resultado == 0 && fuente->largo > 65535) {
        poner_diagnostico(d, "ERR_NUC_02", 1, 1, "Reducí la fuente normalizada a menos de 65536 octetos.");
        resultado = -1;
    }
    free(bloques);
    buffer_liberar(&normalizado);
    return resultado;
}

int ejecutar_proceso(const char *programa, const unsigned char *entrada, size_t largo_entrada,
                     Buffer *salida, Buffer *error, int *estado_salida) {
    const char *tmpdir = getenv("TMPDIR");
    if (!tmpdir || !tmpdir[0] || strlen(tmpdir) + 32 >= PATH_MAX) tmpdir = "/tmp";
    char plantilla[PATH_MAX];
    size_t lt = strlen(tmpdir);
    memcpy(plantilla, tmpdir, lt);
    snprintf(plantilla + lt, sizeof plantilla - lt, "/.prosodia-entrada-XXXXXX");
    int fd = mkstemp(plantilla);
    if (fd < 0) return -1;
    unlink(plantilla);
    size_t escrito = 0;
    while (escrito < largo_entrada) {
        ssize_t n = write(fd, entrada + escrito, largo_entrada - escrito);
        if (n < 0) {
            if (errno == EINTR) continue;
            close(fd);
            return -1;
        }
        escrito += (size_t)n;
    }
    if (lseek(fd, 0, SEEK_SET) < 0) {
        close(fd);
        return -1;
    }
    int tuberia_salida[2], tuberia_error[2];
    if (pipe(tuberia_salida)) {
        close(fd);
        return -1;
    }
    if (pipe(tuberia_error)) {
        close(fd);
        close(tuberia_salida[0]);
        close(tuberia_salida[1]);
        return -1;
    }
    pid_t pid = fork();
    if (pid < 0) {
        close(fd);
        close(tuberia_salida[0]); close(tuberia_salida[1]);
        close(tuberia_error[0]); close(tuberia_error[1]);
        return -1;
    }
    if (pid == 0) {
        dup2(fd, STDIN_FILENO);
        dup2(tuberia_salida[1], STDOUT_FILENO);
        dup2(tuberia_error[1], STDERR_FILENO);
        close(fd);
        close(tuberia_salida[0]); close(tuberia_salida[1]);
        close(tuberia_error[0]); close(tuberia_error[1]);
        execl(programa, programa, (char *)NULL);
        _exit(127);
    }
    close(fd);
    close(tuberia_salida[1]);
    close(tuberia_error[1]);
    struct pollfd vigilados[2];
    vigilados[0].fd = tuberia_salida[0];
    vigilados[0].events = POLLIN;
    vigilados[0].revents = 0;
    vigilados[1].fd = tuberia_error[0];
    vigilados[1].events = POLLIN;
    vigilados[1].revents = 0;
    int abiertos = 2;
    int fallo_memoria = 0;
    unsigned char trozo[8192];
    while (abiertos > 0) {
        int listos = poll(vigilados, 2, -1);
        if (listos < 0) {
            if (errno == EINTR) continue;
            for (int k = 0; k < 2; k++) {
                if (vigilados[k].fd >= 0) close(vigilados[k].fd);
                vigilados[k].fd = -1;
            }
            abiertos = 0;
            fallo_memoria = 1;
            break;
        }
        for (int k = 0; k < 2; k++) {
            if (vigilados[k].fd < 0 || !(vigilados[k].revents & (POLLIN | POLLHUP | POLLERR))) continue;
            ssize_t n = read(vigilados[k].fd, trozo, sizeof trozo);
            if (n > 0) {
                Buffer *destino = k == 0 ? salida : error;
                if (destino && buffer_agregar(destino, trozo, (size_t)n)) fallo_memoria = 1;
            } else if (n == 0) {
                close(vigilados[k].fd);
                vigilados[k].fd = -1;
                abiertos--;
            } else if (errno != EINTR) {
                close(vigilados[k].fd);
                vigilados[k].fd = -1;
                abiertos--;
            }
        }
    }
    for (int k = 0; k < 2; k++) if (vigilados[k].fd >= 0) close(vigilados[k].fd);
    int estado = 0;
    int espera_fallo = 0;
    while (waitpid(pid, &estado, 0) < 0) {
        if (errno != EINTR) { espera_fallo = 1; break; }
    }
    if (estado_salida) *estado_salida = espera_fallo ? 1 : (WIFEXITED(estado) ? WEXITSTATUS(estado) : 128 + WTERMSIG(estado));
    return (fallo_memoria || espera_fallo) ? -1 : 0;
}

int traducir_nativo(const unsigned char *fuente, size_t largo, const char *raiz, Buffer *salida, Diagnostico *d) {
    char programa[4096];
    snprintf(programa, sizeof programa, "%s/binarios/prosodiac_etapa2", raiz);
    Buffer error = {0};
    int estado = 0;
    if (ejecutar_proceso(programa, fuente, largo, salida, &error, &estado)) {
        buffer_liberar(&error);
        return -1;
    }
    if (estado || salida->largo < 4 || memcmp(salida->datos, "\x7f""ELF", 4) != 0) {
        buffer_liberar(&error);
        poner_diagnostico(d, "ERR_NUC_03", 1, 1, "Falló la traducción; reconstruí la semilla.");
        return -1;
    }
    buffer_liberar(&error);
    return 0;
}

static void wasm_entero_sin_signo(Buffer *b, uint64_t valor) {
    do {
        unsigned char octeto = (unsigned char)(valor & 0x7f);
        valor >>= 7;
        if (valor) octeto |= 0x80;
        buffer_poner(b, octeto);
    } while (valor);
}

static void wasm_entero_con_signo(Buffer *b, int64_t valor) {
    for (;;) {
        unsigned char octeto = (unsigned char)(valor & 0x7f);
        valor >>= 7;
        if ((valor == 0 && !(octeto & 0x40)) || (valor == -1 && (octeto & 0x40))) {
            buffer_poner(b, octeto);
            return;
        }
        buffer_poner(b, (unsigned char)(octeto | 0x80));
    }
}

static int wasm_seccion(Buffer *destino, unsigned char identificador, const Buffer *contenido) {
    buffer_poner(destino, identificador);
    wasm_entero_sin_signo(destino, contenido->largo);
    return buffer_agregar(destino, contenido->datos, contenido->largo);
}

static void wop(Buffer *c, unsigned char a) { buffer_poner(c, a); }
static void wop2(Buffer *c, unsigned char a, unsigned char b) { buffer_poner(c, a); buffer_poner(c, b); }
static void wop3(Buffer *c, unsigned char a, unsigned char b, unsigned char d) {
    buffer_poner(c, a); buffer_poner(c, b); buffer_poner(c, d);
}
static void wop4(Buffer *c, unsigned char a, unsigned char b, unsigned char d, unsigned char e) {
    buffer_poner(c, a); buffer_poner(c, b); buffer_poner(c, d); buffer_poner(c, e);
}
static void wi32(Buffer *c, int32_t valor) { wop(c, 0x41); wasm_entero_con_signo(c, valor); }
static void wi64(Buffer *c, int64_t valor) { wop(c, 0x42); wasm_entero_con_signo(c, valor); }
static void wleer(Buffer *c, unsigned char indice) { wop2(c, 0x20, indice); }
static void wfijar(Buffer *c, unsigned char indice) { wop2(c, 0x21, indice); }
static void wretejer(Buffer *c, unsigned char indice) { wop2(c, 0x22, indice); }
static void wsp(Buffer *c) { wleer(c, 1); wi32(c, 8); wop(c, 0x6b); wretejer(c, 1); }
static void wbajar(Buffer *c, unsigned char indice) {
    wleer(c, 1); wop3(c, 0x29, 3, 0); wfijar(c, indice);
    wleer(c, 1); wi32(c, 8); wop(c, 0x6a); wfijar(c, 1);
}

static void wasm_push_const(Buffer *c, int64_t valor) {
    wsp(c); wi64(c, valor); wop3(c, 0x37, 3, 0);
}

static void wasm_push_operacion(Buffer *c, unsigned char operacion, int extender) {
    wsp(c); wleer(c, 3); wleer(c, 2); wop(c, operacion);
    if (extender) wop(c, 0xad);
    wop3(c, 0x37, 3, 0);
}

int emitir_wasm(const unsigned char *datos, size_t largo, const Vocabulario *v, const char *raiz, Buffer *salida, Diagnostico *d) {
    Buffer fuente = {0};
    if (verificar(datos, largo, v, &fuente, d)) {
        buffer_liberar(&fuente);
        return -1;
    }
    char ruta[4096];
    snprintf(ruta, sizeof ruta, "%s/binarios/prosodiac_etapa2", raiz);
    Buffer compilador = {0};
    if (leer_archivo(ruta, &compilador) || compilador.largo < 16384) {
        buffer_liberar(&compilador);
        buffer_liberar(&fuente);
        poner_diagnostico(d, "ERR_NUC_04", 1, 1, "Reconstruí la semilla: falta la plantilla de 16 KiB.");
        return -1;
    }
    const unsigned char *plantilla = compilador.datos;
    const char saludo[] = "Canta la luz sobre el río.\n";
    size_t largo_saludo = sizeof saludo - 1;
    size_t posicion_saludo = (size_t)-1;
    for (size_t i = 0; i + largo_saludo <= 16384; i++) {
        if (memcmp(plantilla + i, saludo, largo_saludo) == 0) {
            posicion_saludo = i;
            break;
        }
    }
    if (posicion_saludo == (size_t)-1) {
        buffer_liberar(&compilador);
        buffer_liberar(&fuente);
        poner_diagnostico(d, "ERR_NUC_04", 1, 1, "La plantilla no contiene el saludo esperado.");
        return -1;
    }
    int32_t direccion_saludo = (int32_t)(0x400000 + posicion_saludo);
    Buffer codigo = {0};
    wi32(&codigo, 0x200000); wi32(&codigo, 0); wop3(&codigo, 0x36, 2, 0);
    wi32(&codigo, 0x2f0000); wfijar(&codigo, 1);
    for (int celda = 0; celda < 11; celda++) {
        wi32(&codigo, 0x800000 + celda * 8); wi64(&codigo, 0); wop3(&codigo, 0x37, 3, 0);
    }
    static const int constantes_indice[] = {22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,58,59,60,61,62};
    static const int64_t constantes_valor[] = {0,1,2,3,4,8,10,80,128,0x900000,0x402000,0x810000,0x820000,
        0xa04000,0xbfffc0,5,0xa00000,0xa00060,0xa00068,0xa00120};
    size_t inicio = 0;
    while (inicio < fuente.largo) {
        size_t fin = inicio;
        while (fin < fuente.largo && fuente.datos[fin] != '\n') fin++;
        char linea[128];
        size_t ll = fin - inicio < sizeof linea - 1 ? fin - inicio : sizeof linea - 1;
        memcpy(linea, fuente.datos + inicio, ll);
        linea[ll] = 0;
        inicio = fin + 1;
        int indice = -1;
        for (int i = 0; i < v->cantidad; i++) {
            if (strcmp(v->versos[i], linea) == 0) { indice = i; break; }
        }
        if (indice < 22) {
            int32_t direccion = 0x800000 + (indice / 2) * 8;
            if (indice % 2 == 0) {
                wbajar(&codigo, 2); wi32(&codigo, direccion); wleer(&codigo, 2); wop3(&codigo, 0x37, 3, 0);
            } else {
                wsp(&codigo); wi32(&codigo, direccion); wop3(&codigo, 0x29, 3, 0); wop3(&codigo, 0x37, 3, 0);
            }
        } else {
            int es_constante = 0;
            for (size_t k = 0; k < sizeof constantes_indice / sizeof constantes_indice[0]; k++) {
                if (constantes_indice[k] == indice) {
                    wasm_push_const(&codigo, constantes_valor[k]);
                    es_constante = 1;
                    break;
                }
            }
            if (es_constante) {
                continue;
            } else if (indice == 37) {
                wi32(&codigo, 0x900000); wleer(&codigo, 0); wop(&codigo, 0x6a); wi32(&codigo, 10); wop3(&codigo, 0x3a, 0, 0);
                wsp(&codigo); wi32(&codigo, 0x900000); wleer(&codigo, 0); wop(&codigo, 0x6a); wi32(&codigo, 1);
                wop(&codigo, 0x6a); wop(&codigo, 0xad); wop3(&codigo, 0x37, 3, 0);
            } else if (indice == 38 || indice == 39 || indice == 40 || indice == 41 || indice == 43) {
                wbajar(&codigo, 2); wbajar(&codigo, 3);
                if (indice == 38) wasm_push_operacion(&codigo, 0x7c, 0);
                else if (indice == 39) wasm_push_operacion(&codigo, 0x7d, 0);
                else if (indice == 40) wasm_push_operacion(&codigo, 0x54, 1);
                else if (indice == 41) wasm_push_operacion(&codigo, 0x51, 1);
                else wasm_push_operacion(&codigo, 0x83, 0);
            } else if (indice == 42) {
                wbajar(&codigo, 2);
                wsp(&codigo); wleer(&codigo, 2); wop(&codigo, 0x50); wop(&codigo, 0xad); wop3(&codigo, 0x37, 3, 0);
            } else if (indice == 44) {
                wbajar(&codigo, 2);
                wsp(&codigo); wleer(&codigo, 2); wop(&codigo, 0xa7); wop3(&codigo, 0x2d, 0, 0);
                wop(&codigo, 0xad); wop3(&codigo, 0x37, 3, 0);
            } else if (indice == 45) {
                wbajar(&codigo, 2);
                wsp(&codigo); wleer(&codigo, 2); wop(&codigo, 0xa7); wop3(&codigo, 0x29, 3, 0); wop3(&codigo, 0x37, 3, 0);
            } else if (indice == 46) {
                wbajar(&codigo, 2); wbajar(&codigo, 3);
                wleer(&codigo, 2); wop(&codigo, 0xa7); wleer(&codigo, 3); wop3(&codigo, 0x37, 3, 0);
            } else if (indice == 47) {
                wbajar(&codigo, 2); wbajar(&codigo, 3);
                wleer(&codigo, 2); wop(&codigo, 0xa7); wleer(&codigo, 3); wop(&codigo, 0xa7); wop3(&codigo, 0x36, 2, 0);
            } else if (indice == 48) {
                wbajar(&codigo, 4); wbajar(&codigo, 3); wbajar(&codigo, 2);
                wleer(&codigo, 3); wop(&codigo, 0xa7); wleer(&codigo, 2); wop(&codigo, 0xa7);
                wleer(&codigo, 4); wop(&codigo, 0xa7); wop4(&codigo, 0xfc, 0x0a, 0x00, 0x00);
            } else if (indice == 49) {
                wop4(&codigo, 0x02, 0x40, 0x03, 0x40);
            } else if (indice == 50) {
                wbajar(&codigo, 2);
                wleer(&codigo, 2); wi64(&codigo, 0); wop(&codigo, 0x52); wop2(&codigo, 0x0d, 0x00);
                wop2(&codigo, 0x0b, 0x0b);
            } else if (indice == 51) {
                wop2(&codigo, 0x02, 0x40);
                wbajar(&codigo, 2);
                wleer(&codigo, 2); wop(&codigo, 0x50); wop2(&codigo, 0x0d, 0x00);
            } else if (indice == 52) {
                wop(&codigo, 0x0b);
            } else if (indice == 53) {
                wop(&codigo, 0x00);
            } else if (indice == 54) {
                wi32(&codigo, 0xa00000); wi32(&codigo, 0x400000); wi32(&codigo, 16384);
                wop4(&codigo, 0xfc, 0x0a, 0x00, 0x00);
            } else if (indice == 55) {
                wbajar(&codigo, 2);
                wi32(&codigo, 0x200000); wop3(&codigo, 0x28, 2, 0); wfijar(&codigo, 5);
                wi32(&codigo, 0x110000); wleer(&codigo, 5); wop(&codigo, 0x6a);
                wi32(&codigo, 0xa00000); wleer(&codigo, 2); wop(&codigo, 0xa7);
                wop4(&codigo, 0xfc, 0x0a, 0x00, 0x00);
                wi32(&codigo, 0x200000); wleer(&codigo, 5); wleer(&codigo, 2); wop(&codigo, 0xa7);
                wop(&codigo, 0x6a); wop3(&codigo, 0x36, 2, 0);
            } else if (indice == 56) {
                wi32(&codigo, 0x200000); wop3(&codigo, 0x28, 2, 0); wfijar(&codigo, 5);
                wi32(&codigo, 0x110000); wleer(&codigo, 5); wop(&codigo, 0x6a);
                wi32(&codigo, direccion_saludo); wi32(&codigo, (int32_t)largo_saludo);
                wop4(&codigo, 0xfc, 0x0a, 0x00, 0x00);
                wi32(&codigo, 0x200000); wleer(&codigo, 5); wi32(&codigo, (int32_t)largo_saludo);
                wop(&codigo, 0x6a); wop3(&codigo, 0x36, 2, 0);
            } else if (indice == 57) {
                wi32(&codigo, 0x200000); wop3(&codigo, 0x28, 2, 0); wop(&codigo, 0x0f);
            } else {
                buffer_liberar(&codigo);
                buffer_liberar(&compilador);
                buffer_liberar(&fuente);
                poner_diagnostico(d, "ERR_NUC_05", 1, 1, "El verso no tiene traducción WebAssembly.");
                return -1;
            }
        }
    }
    wop(&codigo, 0x0b);
    Buffer cuerpo = {0};
    static const unsigned char locales[] = {3, 1, 0x7f, 3, 0x7e, 2, 0x7f};
    buffer_agregar(&cuerpo, locales, sizeof locales);
    buffer_agregar(&cuerpo, codigo.datos, codigo.largo);
    Buffer tipos = {0}, funciones = {0}, memoria = {0}, exportaciones = {0}, codigo_seccion = {0}, datos_seccion = {0};
    static const unsigned char tipos_datos[] = {1, 0x60, 1, 0x7f, 1, 0x7f};
    static const unsigned char funciones_datos[] = {1, 0};
    static const unsigned char memoria_datos[] = {1, 0, 0xc0, 0x01};
    buffer_agregar(&tipos, tipos_datos, sizeof tipos_datos);
    buffer_agregar(&funciones, funciones_datos, sizeof funciones_datos);
    buffer_agregar(&memoria, memoria_datos, sizeof memoria_datos);
    wasm_entero_sin_signo(&exportaciones, 2);
    wasm_entero_sin_signo(&exportaciones, 7); buffer_agregar(&exportaciones, "memoria", 7);
    buffer_poner(&exportaciones, 2); buffer_poner(&exportaciones, 0);
    wasm_entero_sin_signo(&exportaciones, 8); buffer_agregar(&exportaciones, "ejecutar", 8);
    buffer_poner(&exportaciones, 0); buffer_poner(&exportaciones, 0);
    wasm_entero_sin_signo(&codigo_seccion, 1);
    wasm_entero_sin_signo(&codigo_seccion, cuerpo.largo);
    buffer_agregar(&codigo_seccion, cuerpo.datos, cuerpo.largo);
    wasm_entero_sin_signo(&datos_seccion, 1);
    buffer_poner(&datos_seccion, 0);
    buffer_poner(&datos_seccion, 0x41); wasm_entero_con_signo(&datos_seccion, 0x400000); buffer_poner(&datos_seccion, 0x0b);
    wasm_entero_sin_signo(&datos_seccion, 16384);
    buffer_agregar(&datos_seccion, plantilla, 16384);
    buffer_agregar(salida, "\x00" "asm\x01\x00\x00\x00", 8);
    int fallo = 0;
    fallo |= wasm_seccion(salida, 1, &tipos);
    fallo |= wasm_seccion(salida, 3, &funciones);
    fallo |= wasm_seccion(salida, 5, &memoria);
    fallo |= wasm_seccion(salida, 7, &exportaciones);
    fallo |= wasm_seccion(salida, 10, &codigo_seccion);
    fallo |= wasm_seccion(salida, 11, &datos_seccion);
    buffer_liberar(&tipos); buffer_liberar(&funciones); buffer_liberar(&memoria);
    buffer_liberar(&exportaciones); buffer_liberar(&codigo_seccion); buffer_liberar(&datos_seccion);
    buffer_liberar(&cuerpo); buffer_liberar(&codigo); buffer_liberar(&compilador); buffer_liberar(&fuente);
    return fallo ? -1 : 0;
}

int traducir_formato(const unsigned char *datos, size_t largo, const Vocabulario *v, const char *raiz, int wasm,
                     Buffer *salida, Diagnostico *d) {
    if (wasm) return emitir_wasm(datos, largo, v, raiz, salida, d);
    Buffer fuente = {0};
    if (verificar(datos, largo, v, &fuente, d)) {
        buffer_liberar(&fuente);
        return -1;
    }
    int estado = traducir_nativo(fuente.datos, fuente.largo, raiz, salida, d);
    buffer_liberar(&fuente);
    return estado;
}

typedef struct {
    uint32_t estado[8];
    uint64_t bits;
    unsigned char bloque[64];
    size_t usado;
} Sha256;

static uint32_t girar_derecha(uint32_t x, unsigned n) { return (x >> n) | (x << (32 - n)); }

static void sha256_bloque(Sha256 *s, const unsigned char *bloque) {
    static const uint32_t k[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
    uint32_t w[64];
    for (int i = 0; i < 16; i++) {
        w[i] = ((uint32_t)bloque[i * 4] << 24) | ((uint32_t)bloque[i * 4 + 1] << 16) |
               ((uint32_t)bloque[i * 4 + 2] << 8) | bloque[i * 4 + 3];
    }
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = girar_derecha(w[i - 15], 7) ^ girar_derecha(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = girar_derecha(w[i - 2], 17) ^ girar_derecha(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = s->estado[0], b = s->estado[1], c = s->estado[2], d = s->estado[3];
    uint32_t e = s->estado[4], f = s->estado[5], g = s->estado[6], h = s->estado[7];
    for (int i = 0; i < 64; i++) {
        uint32_t s1 = girar_derecha(e, 6) ^ girar_derecha(e, 11) ^ girar_derecha(e, 25);
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t temp1 = h + s1 + ch + k[i] + w[i];
        uint32_t s0 = girar_derecha(a, 2) ^ girar_derecha(a, 13) ^ girar_derecha(a, 22);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t temp2 = s0 + maj;
        h = g; g = f; f = e; e = d + temp1; d = c; c = b; b = a; a = temp1 + temp2;
    }
    s->estado[0] += a; s->estado[1] += b; s->estado[2] += c; s->estado[3] += d;
    s->estado[4] += e; s->estado[5] += f; s->estado[6] += g; s->estado[7] += h;
}

void sha256_hex(const unsigned char *datos, size_t largo, char destino[65]) {
    Sha256 s;
    s.estado[0] = 0x6a09e667; s.estado[1] = 0xbb67ae85; s.estado[2] = 0x3c6ef372; s.estado[3] = 0xa54ff53a;
    s.estado[4] = 0x510e527f; s.estado[5] = 0x9b05688c; s.estado[6] = 0x1f83d9ab; s.estado[7] = 0x5be0cd19;
    s.bits = (uint64_t)largo * 8;
    s.usado = 0;
    size_t i = 0;
    while (i + 64 <= largo) {
        sha256_bloque(&s, datos + i);
        i += 64;
    }
    if (i < largo) {
        memcpy(s.bloque, datos + i, largo - i);
        s.usado = largo - i;
    }
    s.bloque[s.usado++] = 0x80;
    if (s.usado > 56) {
        memset(s.bloque + s.usado, 0, 64 - s.usado);
        sha256_bloque(&s, s.bloque);
        s.usado = 0;
    }
    memset(s.bloque + s.usado, 0, 56 - s.usado);
    for (int j = 0; j < 8; j++) s.bloque[63 - j] = (unsigned char)(s.bits >> (8 * j));
    sha256_bloque(&s, s.bloque);
    static const char hex[] = "0123456789abcdef";
    for (int j = 0; j < 8; j++) {
        for (int k = 0; k < 8; k++) destino[j * 8 + k] = hex[(s.estado[j] >> (28 - 4 * k)) & 0xf];
    }
    destino[64] = 0;
}

uint64_t fnv64(const unsigned char *datos, size_t largo) {
    uint64_t h = 1469598103934665603ULL;
    for (size_t i = 0; i < largo; i++) {
        h ^= datos[i];
        h *= 1099511628211ULL;
    }
    return h;
}

uint32_t cp_minuscula(uint32_t cp) {
    if (cp >= 'A' && cp <= 'Z') return cp + 32;
    switch (cp) {
        case 0xc1: return 0xe1;
        case 0xc9: return 0xe9;
        case 0xcd: return 0xed;
        case 0xd3: return 0xf3;
        case 0xda: return 0xfa;
        case 0xdc: return 0xfc;
        case 0xd1: return 0xf1;
        default: return cp;
    }
}

char cp_plegar(uint32_t cp) {
    cp = cp_minuscula(cp);
    if ((cp >= 'a' && cp <= 'z') || (cp >= '0' && cp <= '9')) return (char)cp;
    switch (cp) {
        case 0xe1: case 0xe0: case 0xe2: case 0xe4: case 0xe3: return 'a';
        case 0xe9: case 0xe8: case 0xea: case 0xeb: return 'e';
        case 0xed: case 0xec: case 0xee: case 0xef: return 'i';
        case 0xf3: case 0xf2: case 0xf4: case 0xf6: case 0xf5: return 'o';
        case 0xfa: case 0xf9: case 0xfb: case 0xfc: case 0xfd: return 'u';
        case 0xf1: return 'n';
        case 0xe7: return 'c';
        default: return ' ';
    }
}
