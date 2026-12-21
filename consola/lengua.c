#include "lengua.h"

#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

static uint64_t fnv64(const unsigned char *datos, size_t largo) {
    uint64_t h = 1469598103934665603ULL;
    for (size_t i = 0; i < largo; i++) { h ^= datos[i]; h *= 1099511628211ULL; }
    return h;
}

static int decodificar(const unsigned char *s, size_t largo, size_t *pos, uint32_t *cp) {
    if (*pos >= largo) return 0;
    unsigned char a = s[*pos];
    if (a < 0x80) { *cp = a; (*pos)++; return 1; }
    unsigned valor; int extra;
    if ((a & 0xe0) == 0xc0) { valor = a & 0x1f; extra = 1; }
    else if ((a & 0xf0) == 0xe0) { valor = a & 0x0f; extra = 2; }
    else if ((a & 0xf8) == 0xf0) { valor = a & 0x07; extra = 3; }
    else return -1;
    if (*pos + (size_t)extra >= largo) return -1;
    for (int i = 1; i <= extra; i++) {
        unsigned char b = s[*pos + (size_t)i];
        if ((b & 0xc0) != 0x80) return -1;
        valor = (valor << 6) | (b & 0x3f);
    }
    *cp = valor;
    *pos += (size_t)extra + 1;
    return 1;
}

static uint32_t minuscula_cp(uint32_t cp) {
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

static int es_letra_cp(uint32_t cp) {
    if (cp >= 'a' && cp <= 'z') return 1;
    if (cp >= 'A' && cp <= 'Z') return 1;
    return cp == 0xf1 || cp == 0xd1 || cp == 0xe1 || cp == 0xe9 || cp == 0xed || cp == 0xf3 ||
           cp == 0xfa || cp == 0xfc || cp == 0xc1 || cp == 0xc9 || cp == 0xcd || cp == 0xd3 ||
           cp == 0xda || cp == 0xdc;
}

static int es_vocal_cp(uint32_t cp) {
    return cp == 'a' || cp == 'e' || cp == 'i' || cp == 'o' || cp == 'u' ||
           cp == 0xe1 || cp == 0xe9 || cp == 0xed || cp == 0xf3 || cp == 0xfa || cp == 0xfc;
}

static int es_fuerte_cp(uint32_t cp) {
    return cp == 'a' || cp == 'e' || cp == 'o' || cp == 0xe1 || cp == 0xe9 || cp == 0xf3;
}

static int es_debil_acentuada_cp(uint32_t cp) { return cp == 0xed || cp == 0xfa; }
static int es_acentuada_cp(uint32_t cp) { return cp == 0xe1 || cp == 0xe9 || cp == 0xed || cp == 0xf3 || cp == 0xfa; }
static int es_terminacion_consonante(uint32_t cp) { return cp == 'n' || cp == 's'; }

int silabear(const char *palabra, int *silabas_salida, int *tonica_salida) {
    size_t largo = strlen(palabra);
    uint32_t crudos[256]; size_t ncrudos = 0;
    for (size_t i = 0; i < largo && ncrudos < 256;) {
        uint32_t cp;
        if (decodificar((const unsigned char *)palabra, largo, &i, &cp) <= 0) break;
        crudos[ncrudos++] = minuscula_cp(cp);
    }
    uint32_t filtrados[256]; size_t n = 0;
    for (size_t i = 0; i < ncrudos; i++) {
        uint32_t cp = crudos[i];
        if (cp == 'h') continue;
        if (cp == 'u' && n > 0 && (filtrados[n - 1] == 'g' || filtrados[n - 1] == 'q') &&
            i + 1 < ncrudos && (crudos[i + 1] == 'e' || crudos[i + 1] == 'i' || crudos[i + 1] == 0xe9 || crudos[i + 1] == 0xed)) continue;
        filtrados[n++] = cp;
    }
    int silabas = 0, tonica = 0;
    size_t i = 0;
    while (i < n) {
        if (!es_vocal_cp(filtrados[i])) { i++; continue; }
        silabas++;
        uint32_t anterior = filtrados[i];
        if (es_acentuada_cp(anterior)) tonica = silabas;
        i++;
        while (i < n && es_vocal_cp(filtrados[i])) {
            uint32_t actual = filtrados[i];
            if ((es_fuerte_cp(anterior) && es_fuerte_cp(actual)) || es_debil_acentuada_cp(anterior) || es_debil_acentuada_cp(actual)) silabas++;
            if (es_acentuada_cp(actual)) tonica = silabas;
            anterior = actual;
            i++;
        }
    }
    if (silabas == 0) silabas = 1;
    int termina_vocal = n > 0 && es_vocal_cp(filtrados[n - 1]);
    int termina_ns = n > 0 && es_terminacion_consonante(filtrados[n - 1]);
    if (tonica == 0) {
        if (silabas == 1) tonica = 1;
        else if (termina_vocal || termina_ns) tonica = silabas - 1;
        else tonica = silabas;
    }
    if (tonica > silabas) tonica = silabas;
    if (silabas_salida) *silabas_salida = silabas;
    if (tonica_salida) *tonica_salida = tonica;
    return silabas;
}

static char plegar_byte(uint32_t cp) {
    cp = minuscula_cp(cp);
    if (cp >= 'a' && cp <= 'z') return (char)cp;
    if (cp >= '0' && cp <= '9') return (char)cp;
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

static void plegar_texto(const char *entrada, char *salida, size_t cap) {
    size_t n = strlen(entrada), i = 0, o = 0;
    while (i < n) {
        uint32_t cp;
        if (decodificar((const unsigned char *)entrada, n, &i, &cp) <= 0) break;
        char c = plegar_byte(cp);
        if (c != ' ' && o + 1 < cap) salida[o++] = c;
    }
    salida[o] = 0;
}

static const char *nombre_categoria(unsigned char c) {
    if (c == 1) return "Verbo";
    if (c == 2) return "Adjetivo";
    if (c == 3) return "Adverbio";
    if (c == 4) return "Funcional";
    return "Sustantivo";
}

int cargar_diccionario(const char *raiz, Diccionario *d) {
    memset(d, 0, sizeof *d);
    char ruta[4096];
    snprintf(ruta, sizeof ruta, "%s/diccionarios/lexico.bin", raiz);
    int fd = open(ruta, O_RDONLY);
    if (fd < 0) return -1;
    struct stat st;
    if (fstat(fd, &st) || st.st_size < 20) { close(fd); return -1; }
    unsigned char *mapa = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (mapa == MAP_FAILED) return -1;
    if (memcmp(mapa, "LEX2", 4) != 0) { munmap(mapa, (size_t)st.st_size); return -1; }
    uint32_t cantidad, cap;
    memcpy(&cantidad, mapa + 4, 4);
    memcpy(&cap, mapa + 8, 4);
    if (cap < 16 || (cap & (cap - 1u)) != 0 || cantidad > 5000000u) {
        munmap(mapa, (size_t)st.st_size);
        return -1;
    }
    size_t cabecera = 12 + (size_t)cap * 4;
    if (cabecera > (size_t)st.st_size) { munmap(mapa, (size_t)st.st_size); return -1; }
    d->blob = mapa;
    d->largo = (size_t)st.st_size;
    d->mapeado = (size_t)st.st_size;
    d->cantidad = cantidad;
    d->tabla = (uint32_t *)(mapa + 12);
    d->capacidad_tabla = cap;
    d->registros = mapa + cabecera;
    return 0;
}

void liberar_diccionario(Diccionario *d) {
    if (!d) return;
    if (d->blob && d->mapeado) munmap(d->blob, d->mapeado);
    memset(d, 0, sizeof *d);
}

static int buscar_pleg(const Diccionario *d, const char *pleg, char *lema, size_t cap, unsigned char *cat) {
    if (!d || !d->tabla) return 0;
    uint64_t h = fnv64((const unsigned char *)pleg, strlen(pleg));
    uint32_t slot = (uint32_t)(h & (d->capacidad_tabla - 1u));
    size_t pleg_len = strlen(pleg);
    const unsigned char *fin = d->blob + d->largo;
    size_t disponible = (size_t)(fin - d->registros);
    for (uint32_t pasos = 0; pasos < d->capacidad_tabla; pasos++) {
        uint32_t offset = d->tabla[slot];
        if (offset == 0xffffffffu) return 0;
        if ((size_t)offset + 6 > disponible) return 0;
        const unsigned char *p = d->registros + offset;
        uint16_t lp, ll;
        memcpy(&lp, p, 2);
        memcpy(&ll, p + 2, 2);
        const char *forma = (const char *)(p + 6);
        if (p + 6 + lp + ll > fin) return 0;
        if (lp == pleg_len && memcmp(forma, pleg, lp) == 0) {
            if (lema && cap) {
                size_t n = ll < cap - 1 ? ll : cap - 1;
                memcpy(lema, forma + lp, n);
                lema[n] = 0;
            }
            if (cat) *cat = p[4];
            return 1;
        }
        slot = (slot + 1u) & (d->capacidad_tabla - 1u);
    }
    return 0;
}

void analizar_morfema(const Diccionario *d, const char *palabra, int linea, int columna, Morfema *m) {
    memset(m, 0, sizeof *m);
    snprintf(m->superficie, sizeof m->superficie, "%s", palabra);
    char pleg[80], lema[80]; unsigned char cat = 0;
    plegar_texto(palabra, pleg, sizeof pleg);
    int ok = buscar_pleg(d, pleg, lema, sizeof lema, &cat);
    if (ok) {
        snprintf(m->lema, sizeof m->lema, "%s", lema);
        snprintf(m->categoria, sizeof m->categoria, "%s", nombre_categoria(cat));
        m->conocida = 1;
    } else {
        snprintf(m->lema, sizeof m->lema, "%s", palabra);
        snprintf(m->categoria, sizeof m->categoria, "Sustantivo");
        m->conocida = 0;
    }
    static const char *dominios[5] = { "sonido", "luz", "espacio", "tiempo", "estado" };
    uint64_t h = fnv64((const unsigned char *)pleg, strlen(pleg));
    snprintf(m->dominio, sizeof m->dominio, "%s", dominios[h % 5]);
    m->linea = linea; m->columna = columna;
    m->silabas = 1; silabear(palabra, &m->silabas, &m->tonica);
    size_t l = strlen(palabra);
    m->genero[0] = 0; snprintf(m->genero, sizeof m->genero, "%s", (l && palabra[l - 1] == 'a') ? "Femenino" : "Masculino");
    snprintf(m->numero, sizeof m->numero, "%s", (l && palabra[l - 1] == 's') ? "Plural" : "Singular");
    snprintf(m->persona, sizeof m->persona, "%s", strcmp(m->categoria, "Verbo") == 0 ? "Tercera" : "Ninguna");
    snprintf(m->tiempo, sizeof m->tiempo, "Ninguno");
    snprintf(m->modo, sizeof m->modo, "Ninguno");
    m->es_vocal_final = l > 0;
    m->empieza_vocal = l > 0 && es_vocal_cp((unsigned char)palabra[0]);
    m->familia_consonante = (int)(h % 5);
    if (ok && cat == 1) {
        strcpy(m->tiempo, "Presente");
        strcpy(m->modo, "Indicativo");
    }
    (void)es_letra_cp;
}
