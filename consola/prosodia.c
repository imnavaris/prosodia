#include "funciones.h"
#include "lengua.h"
#include "mundo.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define PROSODIA_VERSION "1.0.0"

static void obtener_raiz(char *destino, size_t largo) {
    if (largo < 2) {
        if (largo) destino[0] = 0;
        return;
    }
    ssize_t n = readlink("/proc/self/exe", destino, largo - 1);
    if (n <= 0 || (size_t)n >= largo - 1) {
        strcpy(destino, ".");
        return;
    }
    destino[n] = 0;
    char *barra = strrchr(destino, '/');
    if (barra) *barra = 0;
    else strcpy(destino, ".");
}

static int rutas_iguales(const char *a, const char *b) {
    char ra[PATH_MAX], rb[PATH_MAX];
    if (!realpath(a, ra) || !realpath(b, rb)) return 0;
    return strcmp(ra, rb) == 0;
}

static int imprimir_diagnostico(const char *ruta, const Diagnostico *d) {
    fprintf(stderr, "%s:%d:%d: %s: %s\n", ruta, d->linea, d->columna, d->codigo, d->ayuda);
    return 1;
}

static int opcion_admitida(const char *opcion, const char *lista[], int cantidad) {
    for (int i = 0; i < cantidad; i++) {
        if (strcmp(opcion, lista[i]) == 0) return 1;
    }
    return 0;
}

static int corridas_validas(const char *texto) {
    size_t largo = strlen(texto);
    if (largo < 1 || largo > 4) return 0;
    if (texto[0] < '1' || texto[0] > '9') return 0;
    for (size_t i = 1; i < largo; i++) {
        if (texto[i] < '0' || texto[i] > '9') return 0;
    }
    return 1;
}

static int es_poema_extendido(const unsigned char *datos, size_t largo, const Vocabulario *v) {
    Buffer normalizado = {0};
    Diagnostico d;
    memset(&d, 0, sizeof d);
    if (normalizar_nfc(datos, largo, &normalizado, &d)) {
        buffer_liberar(&normalizado);
        return 0;
    }
    int no_vacios = 0, coinciden = 0;
    size_t inicio = 0;
    while (inicio <= normalizado.largo) {
        size_t fin = inicio;
        while (fin < normalizado.largo && normalizado.datos[fin] != '\n') fin++;
        Buffer linea = {0};
        int pendiente = 0;
        for (size_t i = inicio; i < fin; i++) {
            unsigned char c = normalizado.datos[i];
            if (c == ' ') {
                pendiente = linea.largo > 0;
            } else {
                if (pendiente) { buffer_poner(&linea, ' '); pendiente = 0; }
                buffer_poner(&linea, c);
            }
        }
        buffer_poner(&linea, 0);
        if (linea.largo > 1) {
            no_vacios++;
            for (int i = 0; i < v->cantidad; i++) {
                if (strcmp((char *)linea.datos, v->versos[i]) == 0) { coinciden++; break; }
            }
        }
        buffer_liberar(&linea);
        if (fin >= normalizado.largo) break;
        inicio = fin + 1;
    }
    buffer_liberar(&normalizado);
    if (no_vacios > 0 && coinciden == no_vacios) return 0;
    if (coinciden > 0 && no_vacios <= 3) return 0;
    return 1;
}

static int ejecutar_programa(const char *ruta, int *estado) {
    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        execl(ruta, ruta, (char *)NULL);
        _exit(127);
    }
    int valor = 0;
    while (waitpid(pid, &valor, 0) < 0) {
        if (errno != EINTR) return -1;
    }
    if (WIFEXITED(valor)) *estado = WEXITSTATUS(valor);
    else *estado = 128 + WTERMSIG(valor);
    return 0;
}

static int lanzar_destino(const char *ruta, int juego) {
    printf("Ejecutando %s%s\n", ruta, juego ? " --juego" : "");
    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0) return 1;
    if (pid == 0) {
        if (juego) execl(ruta, ruta, "--juego", (char *)NULL);
        else execl(ruta, ruta, (char *)NULL);
        _exit(127);
    }
    int valor = 0;
    while (waitpid(pid, &valor, 0) < 0) {
        if (errno != EINTR) return 1;
    }
    if (WIFEXITED(valor)) return WEXITSTATUS(valor);
    return 128 + WTERMSIG(valor);
}

static long long ahora_ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (long long)t.tv_sec * 1000000000LL + (long long)t.tv_nsec;
}

static void nombre_desde_ruta(const char *ruta, char *destino, size_t cap) {
    const char *base = strrchr(ruta, '/');
    base = base ? base + 1 : ruta;
    size_t l = strlen(base);
    if (l > 4 && strcmp(base + l - 4, ".prs") == 0) l -= 4;
    if (l >= cap) l = cap - 1;
    memcpy(destino, base, l);
    destino[l] = 0;
}

static int ejecutar_huella_prosodia(const char *raiz, const Mundo *m, Buffer *salida) {
    Buffer guion = {0};
    uint64_t h = 1469598103934665603ULL;
    for (int i = 0; i < m->cantidad_entidades; i++) {
        const EntidadMundo *e = &m->entidades[i];
        uint64_t v = (uint64_t)e->semilla ^ (uint64_t)(e->forma * 131 + e->dominio * 17);
        for (int k = 0; k < 6; k++) {
            unsigned char op = (unsigned char)(1 + ((v >> (k * 5)) % 3));
            buffer_poner(&guion, op);
        }
        buffer_poner(&guion, 4);
        h ^= (uint64_t)e->semilla + (uint64_t)i;
    }
    for (int i = 0; i < m->cantidad_reglas; i++) {
        const ReglaMundo *r = &m->reglas[i];
        uint64_t v = (uint64_t)(r->frecuencia * 31 + r->accion * 7 + r->entidad * 3) ^ (uint64_t)(r->fuerza * 1000.0);
        buffer_poner(&guion, (unsigned char)(1 + (v % 3)));
        buffer_poner(&guion, (unsigned char)(1 + ((v >> 7) % 3)));
        buffer_poner(&guion, 3);
        buffer_poner(&guion, 4);
        h ^= v;
    }
    if (guion.largo == 0) buffer_poner(&guion, 4);
    buffer_poner(&guion, '\n');
    char programa[PATH_MAX];
    snprintf(programa, sizeof programa, "%s/binarios/interprete_plan", raiz);
    Buffer err = {0};
    int estado = 0;
    int fallo = ejecutar_proceso(programa, guion.datos, guion.largo, salida, &err, &estado);
    buffer_liberar(&err);
    buffer_liberar(&guion);
    if (fallo || estado != 0) return -1;
    (void)h;
    return 0;
}

static int empaquetar_nativo(const char *raiz, const Mundo *m, const char *destino) {
    const char *reproductor_env = getenv("PROSODIA_REPRODUCTOR");
    if (reproductor_env && reproductor_env[0] && strlen(reproductor_env) >= PATH_MAX) {
        fprintf(stderr, "Ruta de reproductor demasiado larga.\n");
        return 1;
    }
    char plantilla[PATH_MAX];
    if (reproductor_env && reproductor_env[0]) snprintf(plantilla, sizeof plantilla, "%s", reproductor_env);
    else snprintf(plantilla, sizeof plantilla, "%s/binarios/reproductor", raiz);
    if (rutas_iguales(destino, plantilla)) {
        fprintf(stderr, "Elegí otra ruta para no sobrescribir el reproductor.\n");
        return 1;
    }
    Buffer repro = {0}, plan = {0}, total = {0};
    if (leer_archivo(plantilla, &repro)) {
        fprintf(stderr, "Falta el reproductor en %s. Ejecutá ./construir.\n", plantilla);
        return 1;
    }
    if (serializar_mundo(m, &plan)) {
        buffer_liberar(&repro);
        return 1;
    }
    const char magia[9] = "PRSPLAN1";
    uint64_t len = plan.largo;
    int error = buffer_agregar(&total, repro.datos, repro.largo) ||
                buffer_agregar(&total, plan.datos, plan.largo) ||
                buffer_agregar(&total, magia, 8) ||
                buffer_agregar(&total, &len, sizeof len);
    int r = error ? -1 : escribir_archivo_atomico(destino, total.datos, total.largo, 0755);
    buffer_liberar(&total);
    buffer_liberar(&plan);
    buffer_liberar(&repro);
    if (r) {
        fprintf(stderr, "No se pudo escribir el ejecutable autónomo.\n");
        return 1;
    }
    return 0;
}

int main(int argc, char **argv) {
    char raiz[PATH_MAX];
    obtener_raiz(raiz, sizeof raiz);
    if (argc >= 2 && (strcmp(argv[1], "vivo") == 0 || strcmp(argv[1], "live") == 0 ||
                      strcmp(argv[1], "gui") == 0)) {
        char programa[PATH_MAX];
        int n = snprintf(programa, sizeof programa, "%s/binarios/vivo", raiz);
        if (n < 0 || (size_t)n >= sizeof programa) {
            fprintf(stderr, "Ruta del intérprete vivo demasiado larga.\n");
            return 1;
        }
        setenv("PROSODIA_RAIZ", raiz, 1);
        char **args = calloc((size_t)argc, sizeof(char *));
        if (!args) return 1;
        args[0] = "vivo";
        for (int i = 2; i < argc; i++) args[i - 1] = argv[i];
        execv(programa, args);
        fprintf(stderr, "No se pudo iniciar el intérprete vivo en %s. Ejecutá ./construir.\n", programa);
        free(args);
        return 1;
    }
    if (argc < 2 || strcmp(argv[1], "ayuda") == 0 || strcmp(argv[1], "--ayuda") == 0) {
        printf("Prosodia %s\n", PROSODIA_VERSION);
        printf("Uso: ./prosodia verificar|compilar|ejecutar|determinismo|medir|analizar|huella archivo.prs\n");
        printf("     ./prosodia vivo [archivo.prs] [--salida carpeta] [--prueba]\n");
        printf("     ./prosodia gui [archivo.prs]\n");
        printf("     ./prosodia poema archivo.c [--salida archivo.prs]\n");
        printf("     ./prosodia vocabulario\n");
        printf("     ./prosodia version\n");
        printf("Opciones: ejecutar --salida carpeta; determinismo --corridas cantidad;\n");
        printf("          compilar --destino nativo|wasm|mundo --salida ruta [--ver] [--juego]\n");
        return 0;
    }
    if (strcmp(argv[1], "version") == 0 || strcmp(argv[1], "--version") == 0) {
        printf("Prosodia %s\n", PROSODIA_VERSION);
        return 0;
    }
    Vocabulario vocabulario;
    if (cargar_vocabulario(raiz, &vocabulario)) {
        fprintf(stderr, "No se pudo acceder a la fuente, al compilador o al destino. Revisá los permisos y ejecutá ./construir.\n");
        return 1;
    }
    const char *orden = argv[1];
    if (strcmp(orden, "vocabulario") == 0) {
        for (int i = 0; i < vocabulario.cantidad; i++) printf("%s\n", vocabulario.versos[i]);
        liberar_vocabulario(&vocabulario);
        return 0;
    }
    if ((strcmp(orden, "verificar") != 0 && strcmp(orden, "compilar") != 0 && strcmp(orden, "ejecutar") != 0 &&
         strcmp(orden, "determinismo") != 0 && strcmp(orden, "medir") != 0 && strcmp(orden, "analizar") != 0 &&
         strcmp(orden, "poema") != 0 && strcmp(orden, "huella") != 0) || argc < 3) {
        fprintf(stderr, "Comando desconocido o incompleto. Consultá ./prosodia ayuda.\n");
        liberar_vocabulario(&vocabulario);
        return 1;
    }
    const char *ruta = argv[2];
    size_t largo_ruta = strlen(ruta);
    int ruta_prs = largo_ruta >= 4 && strcmp(ruta + largo_ruta - 4, ".prs") == 0;
    int ruta_c = largo_ruta >= 2 && strcmp(ruta + largo_ruta - 2, ".c") == 0;
    if (strcmp(orden, "poema") == 0) {
        if (!ruta_c) {
            fprintf(stderr, "Se requiere un archivo .c para traducir a poema.\n");
            liberar_vocabulario(&vocabulario);
            return 1;
        }
    } else if (!ruta_prs) {
        fprintf(stderr, "Se requiere un archivo .prs.\n");
        liberar_vocabulario(&vocabulario);
        return 1;
    }
    const char *admitidas[2];
    int cantidad_admitidas = 0;
    if (strcmp(orden, "compilar") == 0) {
        admitidas[0] = "--destino";
        admitidas[1] = "--salida";
        cantidad_admitidas = 2;
    } else if (strcmp(orden, "determinismo") == 0) {
        admitidas[0] = "--corridas";
        admitidas[1] = "--destino";
        cantidad_admitidas = 2;
    } else if (strcmp(orden, "poema") == 0) {
        admitidas[0] = "--salida";
        cantidad_admitidas = 1;
    } else if (strcmp(orden, "ejecutar") == 0) {
        admitidas[0] = "--salida";
        cantidad_admitidas = 1;
    }
    int cantidad_opciones = argc - 3;
    const char *valor_destino = "nativo";
    const char *valor_salida = NULL;
    const char *valor_corridas = "10";
    int ver_resultado = 0;
    int opcion_juego = 0;
    for (int i = 0; i < cantidad_opciones;) {
        const char *clave = argv[3 + i];
        if (strcmp(orden, "compilar") == 0 && strcmp(clave, "--ver") == 0) {
            ver_resultado = 1;
            i++;
            continue;
        }
        if (strcmp(orden, "compilar") == 0 && strcmp(clave, "--juego") == 0) {
            opcion_juego = 1;
            ver_resultado = 1;
            i++;
            continue;
        }
        if (i + 1 >= cantidad_opciones) {
            fprintf(stderr, "Opción no admitida. Consultá ./prosodia ayuda.\n");
            liberar_vocabulario(&vocabulario);
            return 1;
        }
        const char *valor = argv[4 + i];
        if (!opcion_admitida(clave, admitidas, cantidad_admitidas)) {
            fprintf(stderr, "Opción no admitida. Consultá ./prosodia ayuda.\n");
            liberar_vocabulario(&vocabulario);
            return 1;
        }
        if (strcmp(clave, "--destino") == 0) valor_destino = valor;
        else if (strcmp(clave, "--salida") == 0) valor_salida = valor;
        else if (strcmp(clave, "--corridas") == 0) valor_corridas = valor;
        i += 2;
    }
    int wasm = 0;
    int mundo_score = 0;
    if (strcmp(valor_destino, "nativo") == 0) wasm = 0;
    else if (strcmp(valor_destino, "wasm") == 0) wasm = 1;
    else if (strcmp(valor_destino, "mundo") == 0) mundo_score = 1;
    else {
        fprintf(stderr, "Usá --destino nativo, wasm o mundo.\n");
        liberar_vocabulario(&vocabulario);
        return 1;
    }
    if (!corridas_validas(valor_corridas)) {
        fprintf(stderr, "Usá entre una y nueve mil novecientas noventa y nueve corridas.\n");
        liberar_vocabulario(&vocabulario);
        return 1;
    }
    if (ver_resultado && (wasm || mundo_score)) {
        fprintf(stderr, "Usá --ver solo con destino nativo.\n");
        liberar_vocabulario(&vocabulario);
        return 1;
    }
    int corridas = atoi(valor_corridas);
    Buffer datos = {0};
    if (leer_archivo(ruta, &datos)) {
        fprintf(stderr, "No se pudo leer %s.\n", ruta);
        buffer_liberar(&datos);
        liberar_vocabulario(&vocabulario);
        return 1;
    }
    if (strcmp(orden, "poema") == 0) {
        Buffer poema = {0};
        Diagnostico dp;
        memset(&dp, 0, sizeof dp);
        if (importar_c_a_poema(datos.datos, datos.largo, &poema, &dp)) {
            int codigo = imprimir_diagnostico(ruta, &dp);
            buffer_liberar(&poema);
            buffer_liberar(&datos);
            liberar_vocabulario(&vocabulario);
            return codigo;
        }
        if (valor_salida) {
            if (rutas_iguales(valor_salida, ruta)) {
                fprintf(stderr, "Elegí otra ruta para no sobrescribir el archivo C.\n");
                buffer_liberar(&poema);
                buffer_liberar(&datos);
                liberar_vocabulario(&vocabulario);
                return 1;
            }
            if (escribir_archivo_atomico(valor_salida, poema.datos, poema.largo, 0644)) {
                fprintf(stderr, "No se pudo escribir el poema de salida.\n");
                buffer_liberar(&poema);
                buffer_liberar(&datos);
                liberar_vocabulario(&vocabulario);
                return 1;
            }
        } else {
            if (fwrite(poema.datos, 1, poema.largo, stdout) != poema.largo || ferror(stdout) || fflush(stdout) != 0) {
                fprintf(stderr, "No se pudo escribir el poema en la salida estándar.\n");
                buffer_liberar(&poema);
                buffer_liberar(&datos);
                liberar_vocabulario(&vocabulario);
                return 1;
            }
        }
        buffer_liberar(&poema);
        buffer_liberar(&datos);
        liberar_vocabulario(&vocabulario);
        return 0;
    }
    long long inicio = ahora_ns();
    int extendido = es_poema_extendido(datos.datos, datos.largo, &vocabulario);
    if (extendido) {
        Diccionario dic;
        int hay_dic = cargar_diccionario(raiz, &dic) == 0;
        Mundo mundo;
        Diagnostico dp;
        memset(&dp, 0, sizeof dp);
        if (analizar_mundo(datos.datos, datos.largo, hay_dic ? &dic : NULL, &mundo, &dp)) {
            int codigo = imprimir_diagnostico(ruta, &dp);
            if (hay_dic) liberar_diccionario(&dic);
            buffer_liberar(&datos);
            liberar_vocabulario(&vocabulario);
            return codigo;
        }
        int salida = 0;
        if (strcmp(orden, "verificar") == 0) {
            printf("Poema válido: %d versos, %d entidades, %d acciones.\n",
                   mundo.versos, mundo.cantidad_entidades, mundo.cantidad_reglas);
        } else if (strcmp(orden, "analizar") == 0) {
            Buffer desc = {0};
            describir_mundo(&mundo, &desc);
            if (desc.largo && fwrite(desc.datos, 1, desc.largo, stdout) != desc.largo) {
                fprintf(stderr, "No se pudo escribir el análisis en la salida estándar.\n");
                salida = 1;
            }
            buffer_liberar(&desc);
        } else if (strcmp(orden, "huella") == 0) {
            Buffer huella = {0};
            if (ejecutar_huella_prosodia(raiz, &mundo, &huella)) {
                fprintf(stderr, "No se pudo ejecutar el intérprete Prosodia.\n");
                salida = 1;
            } else {
                printf("Huella Prosodia (%zu octetos): ", huella.largo);
                for (size_t i = 0; i < huella.largo && i < 64; i++) printf("%02x", huella.datos[i]);
                printf("\n");
            }
            buffer_liberar(&huella);
        } else if (strcmp(orden, "ejecutar") == 0) {
            const char *carpeta = valor_salida ? valor_salida : "salida";
            char nombre[200];
            nombre_desde_ruta(ruta, nombre, sizeof nombre);
            ResultadoMundo r;
            if (ejecutar_mundo(&mundo, carpeta, nombre, 1, &r)) {
                fprintf(stderr, "No se pudo ejecutar la escena del poema.\n");
                salida = 1;
            } else {
                printf("Escena %s/%s: %d cuadros (%dx%d), %d muestras de audio\n",
                       carpeta, nombre, r.cuadros, r.ancho, r.alto, r.muestras);
                printf("Plan SHA-256: %s\n", mundo.hash);
                printf("Cuadros SHA-256: %s\n", r.hash_cuadros);
                printf("Audio SHA-256: %s\n", r.hash_audio);
            }
        } else if (strcmp(orden, "determinismo") == 0) {
            ResultadoMundo base;
            if (ejecutar_mundo(&mundo, NULL, "", 0, &base)) {
                fprintf(stderr, "No se pudo ejecutar la escena del poema.\n");
                salida = 1;
            }
            for (int i = 1; salida == 0 && i < corridas; i++) {
                ResultadoMundo r;
                if (ejecutar_mundo(&mundo, NULL, "", 0, &r)) {
                    fprintf(stderr, "No se pudo ejecutar la escena del poema.\n");
                    salida = 1;
                    break;
                }
                if (strcmp(r.hash_cuadros, base.hash_cuadros) != 0 || strcmp(r.hash_audio, base.hash_audio) != 0) {
                    fprintf(stderr, "Divergencia en la escena del poema.\n");
                    salida = 1;
                }
            }
            if (salida == 0) {
                printf("%d poemas idénticos. Plan: %s; cuadros: %s; audio: %s\n",
                       corridas, mundo.hash, base.hash_cuadros, base.hash_audio);
            }
        } else if (strcmp(orden, "medir") == 0) {
            ResultadoMundo r;
            if (ejecutar_mundo(&mundo, NULL, "", 0, &r)) {
                fprintf(stderr, "No se pudo ejecutar la escena del poema.\n");
                salida = 1;
            } else printf("Lectura y escena en nanosegundos: %lld\n", ahora_ns() - inicio);
        } else if (strcmp(orden, "compilar") == 0) {
            if (wasm) {
                fprintf(stderr, "El destino wasm solo cubre el núcleo canónico.\n");
                salida = 1;
            } else {
                char destino[PATH_MAX];
                int escrito = 0;
                if (valor_salida) escrito = snprintf(destino, sizeof destino, "%s", valor_salida);
                else if (mundo_score) escrito = snprintf(destino, sizeof destino, "%.*s.mundo", (int)(largo_ruta - 4), ruta);
                else escrito = snprintf(destino, sizeof destino, "%.*s", (int)(largo_ruta - 4), ruta);
                if (escrito < 0 || (size_t)escrito >= sizeof destino) {
                    fprintf(stderr, "Ruta de salida demasiado larga.\n");
                    salida = 1;
                } else if (rutas_iguales(destino, ruta)) {
                    fprintf(stderr, "Elegí otra ruta para no sobrescribir la fuente.\n");
                    salida = 1;
                } else if (mundo_score) {
                    Buffer desc = {0};
                    describir_mundo(&mundo, &desc);
                    if (escribir_archivo_atomico(destino, desc.datos, desc.largo, 0644)) {
                        fprintf(stderr, "No se pudo escribir la partitura del poema.\n");
                        salida = 1;
                    }
                    buffer_liberar(&desc);
                } else {
                    salida = empaquetar_nativo(raiz, &mundo, destino);
                    if (salida == 0 && ver_resultado) salida = lanzar_destino(destino, opcion_juego);
                }
            }
        }
        if (hay_dic) liberar_diccionario(&dic);
        buffer_liberar(&datos);
        liberar_vocabulario(&vocabulario);
        return salida;
    }
    if (strcmp(orden, "analizar") == 0 || strcmp(orden, "huella") == 0) {
        fprintf(stderr, "Comando disponible solo para poemas libres.\n");
        buffer_liberar(&datos);
        liberar_vocabulario(&vocabulario);
        return 1;
    }
    Buffer binario = {0};
    Diagnostico d;
    memset(&d, 0, sizeof d);
    if (traducir_formato(datos.datos, datos.largo, &vocabulario, raiz, wasm, &binario, &d)) {
        int codigo = imprimir_diagnostico(ruta, &d);
        buffer_liberar(&binario);
        buffer_liberar(&datos);
        liberar_vocabulario(&vocabulario);
        return codigo;
    }
    int salida = 0;
    if (strcmp(orden, "medir") == 0) {
        printf("Validación y compilación en nanosegundos: %lld\n", ahora_ns() - inicio);
    } else if (strcmp(orden, "determinismo") == 0) {
        for (int i = 1; i < corridas; i++) {
            Buffer otro = {0};
            if (traducir_formato(datos.datos, datos.largo, &vocabulario, raiz, wasm, &otro, &d)) {
                salida = imprimir_diagnostico(ruta, &d);
                buffer_liberar(&otro);
                break;
            }
            if (otro.largo != binario.largo || (otro.largo && memcmp(otro.datos, binario.datos, otro.largo) != 0)) {
                fprintf(stderr, "Divergencia binaria.\n");
                salida = 1;
                buffer_liberar(&otro);
                break;
            }
            buffer_liberar(&otro);
        }
        if (salida == 0) {
            char hex[65];
            sha256_hex(binario.datos, binario.largo, hex);
            if (wasm) printf("%d módulos idénticos. SHA-256: %s\n", corridas, hex);
            else printf("%d ejecutables idénticos. SHA-256: %s\n", corridas, hex);
        }
    } else if (strcmp(orden, "verificar") == 0) {
        printf("Poema válido para el núcleo de arranque.\n");
    } else if (strcmp(orden, "compilar") == 0) {
        char destino[PATH_MAX];
        int escrito = 0;
        if (valor_salida) {
            escrito = snprintf(destino, sizeof destino, "%s", valor_salida);
        } else if (wasm) {
            escrito = snprintf(destino, sizeof destino, "%.*s.wasm", (int)(largo_ruta - 4), ruta);
        } else {
            escrito = snprintf(destino, sizeof destino, "%.*s", (int)(largo_ruta - 4), ruta);
        }
        char compilador_ruta[PATH_MAX];
        int escrito_compilador = snprintf(compilador_ruta, sizeof compilador_ruta, "%s/binarios/prosodiac_etapa2", raiz);
        if (escrito < 0 || (size_t)escrito >= sizeof destino || escrito_compilador < 0 ||
            (size_t)escrito_compilador >= sizeof compilador_ruta) {
            fprintf(stderr, "Ruta de salida demasiado larga.\n");
            salida = 1;
        } else if (mundo_score) {
            fprintf(stderr, "El destino mundo solo cubre poemas libres.\n");
            salida = 1;
        } else if (rutas_iguales(destino, ruta) || rutas_iguales(destino, compilador_ruta)) {
            fprintf(stderr, "Elegí otra ruta para no sobrescribir la fuente ni el compilador.\n");
            salida = 1;
        } else if (escribir_archivo_atomico(destino, binario.datos, binario.largo, wasm ? 0644 : 0755)) {
            fprintf(stderr, "No se pudo acceder a la fuente, al compilador o al destino. Revisá los permisos y ejecutá ./construir.\n");
            salida = 1;
        } else if (ver_resultado) {
            salida = lanzar_destino(destino, opcion_juego);
        }
    } else if (strcmp(orden, "ejecutar") == 0) {
        const char *tmpdir = getenv("TMPDIR");
        if (!tmpdir || !tmpdir[0] || strlen(tmpdir) + 32 >= PATH_MAX) tmpdir = "/tmp";
        char plantilla[PATH_MAX];
        size_t lt = strlen(tmpdir);
        memcpy(plantilla, tmpdir, lt);
        snprintf(plantilla + lt, sizeof plantilla - lt, "/.prosodia-ejecutar-XXXXXX");
        int fd = mkstemp(plantilla);
        if (fd < 0) {
            fprintf(stderr, "No se pudo acceder a la fuente, al compilador o al destino. Revisá los permisos y ejecutá ./construir.\n");
            salida = 1;
        } else {
            size_t escrito = 0;
            int fallo = 0;
            while (escrito < binario.largo) {
                ssize_t n = write(fd, binario.datos + escrito, binario.largo - escrito);
                if (n < 0) {
                    if (errno == EINTR) continue;
                    fallo = 1;
                    break;
                }
                escrito += (size_t)n;
            }
            if (!fallo && fchmod(fd, 0700)) fallo = 1;
            if (close(fd)) fallo = 1;
            if (fallo) {
                unlink(plantilla);
                fprintf(stderr, "No se pudo acceder a la fuente, al compilador o al destino. Revisá los permisos y ejecutá ./construir.\n");
                salida = 1;
            } else {
                int estado = 0;
                if (ejecutar_programa(plantilla, &estado)) {
                    fprintf(stderr, "No se pudo acceder a la fuente, al compilador o al destino. Revisá los permisos y ejecutá ./construir.\n");
                    salida = 1;
                } else {
                    salida = estado;
                }
                unlink(plantilla);
            }
        }
    }
    buffer_liberar(&binario);
    buffer_liberar(&datos);
    liberar_vocabulario(&vocabulario);
    return salida;
}
