#include "mundo.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#ifdef USAR_SDL
#include <SDL2/SDL.h>
#endif

typedef struct {
    Mundo mundo;
    int valido;
    Buffer poema;
    const char *archivo;
    const char *carpeta;
    const Diccionario *dic;
    int firma_existe;
    time_t firma_sec;
    long firma_nsec;
    unsigned long version;
    char estado[512];
    int ultimo_ok;
    double ultimo_ms;
    int nversos;
    int nentidades;
    int nacciones;
} Vivo;

static double ahora_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1000.0 + (double)t.tv_nsec / 1000000.0;
}

static void obtener_raiz(char *destino, size_t largo) {
    const char *env = getenv("PROSODIA_RAIZ");
    if (env && env[0]) {
        snprintf(destino, largo, "%s", env);
        return;
    }
    ssize_t n = readlink("/proc/self/exe", destino, largo - 1);
    if (n <= 0 || (size_t)n >= largo - 1) {
        snprintf(destino, largo, ".");
        return;
    }
    destino[n] = 0;
    char *barra = strrchr(destino, '/');
    if (!barra) { snprintf(destino, largo, "."); return; }
    *barra = 0;
    barra = strrchr(destino, '/');
    if (barra) *barra = 0;
    else snprintf(destino, largo, ".");
}

static void anunciar(const char *texto) {
    printf("%s", texto);
    fflush(stdout);
}

static int leer_firma(const char *ruta, time_t *sec, long *nsec) {
    struct stat st;
    if (stat(ruta, &st) != 0) return -1;
    *sec = st.st_mtim.tv_sec;
    *nsec = st.st_mtim.tv_nsec;
    return 0;
}

static int actualizar_desde_datos(Vivo *v, const unsigned char *datos, size_t largo, int mostrar) {
    if (largo == 0) {
        v->valido = 0;
        v->ultimo_ok = 1;
        v->ultimo_ms = 0.0;
        v->nversos = 0;
        v->nentidades = 0;
        v->nacciones = 0;
        snprintf(v->estado, sizeof v->estado, "Poema vacío. Escribí un poema y presioná Enter.");
        v->version++;
        if (mostrar) anunciar("Vivo: poema vacío.\n");
        return 0;
    }
    double inicio = ahora_ms();
    Mundo nuevo;
    Diagnostico d;
    memset(&d, 0, sizeof d);
    if (analizar_mundo(datos, largo, v->dic, &nuevo, &d)) {
        double ms = ahora_ms() - inicio;
        v->ultimo_ok = 0;
        v->ultimo_ms = ms;
        snprintf(v->estado, sizeof v->estado, "Error %s (%d:%d): %s", d.codigo, d.linea, d.columna, d.ayuda);
        if (mostrar) {
            fprintf(stderr, "Vivo: %d:%d: %s: %s\n", d.linea, d.columna, d.codigo, d.ayuda);
            fflush(stderr);
        }
        return -1;
    }
    double ms = ahora_ms() - inicio;
    v->mundo = nuevo;
    v->valido = 1;
    v->ultimo_ok = 1;
    v->ultimo_ms = ms;
    v->nversos = nuevo.versos;
    v->nentidades = nuevo.cantidad_entidades;
    v->nacciones = nuevo.cantidad_reglas;
    v->version++;
    snprintf(v->estado, sizeof v->estado, "%d versos · %d entidades · %d acciones · %.1f ms · plan %.8s",
             nuevo.versos, nuevo.cantidad_entidades, nuevo.cantidad_reglas, ms, nuevo.hash);
    if (mostrar) {
        printf("Vivo: %s\n", v->estado);
        fflush(stdout);
        if (v->carpeta) {
            ResultadoMundo r;
            if (ejecutar_mundo(&nuevo, v->carpeta, "vivo", 1, &r)) {
                fprintf(stderr, "Vivo: no se pudo escribir la escena en %s\n", v->carpeta);
                fflush(stderr);
            } else {
                printf("Escena %s/vivo: cuadros %s · audio %s\n", v->carpeta, r.hash_cuadros, r.hash_audio);
                fflush(stdout);
            }
        }
    } else if (v->carpeta) {
        ResultadoMundo r;
        ejecutar_mundo(&nuevo, v->carpeta, "vivo", 1, &r);
    }
    return 0;
}

static int actualizar_desde_archivo(Vivo *v, int mostrar) {
    Buffer datos = {0};
    if (leer_archivo(v->archivo, &datos)) {
        if (mostrar) {
            fprintf(stderr, "Vivo: no se pudo leer %s\n", v->archivo);
            fflush(stderr);
        }
        buffer_liberar(&datos);
        return -1;
    }
    int r = actualizar_desde_datos(v, datos.datos, datos.largo, mostrar);
    buffer_liberar(&datos);
    return r;
}

static int revisar_archivo(Vivo *v, int mostrar) {
    if (!v->archivo) return 0;
    time_t s;
    long ns;
    if (leer_firma(v->archivo, &s, &ns) != 0) {
        if (v->firma_existe) {
            v->firma_existe = 0;
            if (mostrar) {
                fprintf(stderr, "Vivo: esperando %s...\n", v->archivo);
                fflush(stderr);
            }
        }
        return 0;
    }
    if (!v->firma_existe || s != v->firma_sec || ns != v->firma_nsec) {
        v->firma_existe = 1;
        v->firma_sec = s;
        v->firma_nsec = ns;
        actualizar_desde_archivo(v, mostrar);
        return 1;
    }
    return 0;
}

static void recortar_linea(char *linea) {
    size_t l = strlen(linea);
    while (l && (linea[l - 1] == '\n' || linea[l - 1] == '\r')) linea[--l] = 0;
}

static void quitar_ultima_linea(Buffer *poema) {
    if (poema->largo == 0) return;
    poema->largo--;
    while (poema->largo > 0 && poema->datos[poema->largo - 1] != '\n') poema->largo--;
    if (poema->largo > 0 && poema->datos[poema->largo - 1] == '\n') poema->largo--;
    if (poema->largo > 0) poema->largo++;
}

static void procesar_linea(Vivo *v, char *linea, int *salir, int mostrar, int permitir_edicion) {
    recortar_linea(linea);
    if (!linea[0]) return;
    if (strcmp(linea, ".salir") == 0 || strcmp(linea, ":q") == 0) {
        *salir = 1;
        return;
    }
    if (strcmp(linea, ".recargar") == 0) {
        if (v->archivo) { v->firma_existe = 0; revisar_archivo(v, mostrar); }
        else if (mostrar) anunciar("Vivo: no hay archivo para recargar.\n");
        return;
    }
    if (strcmp(linea, ".limpiar") == 0) {
        v->poema.largo = 0;
        actualizar_desde_datos(v, NULL, 0, mostrar);
        return;
    }
    if (strcmp(linea, ".atras") == 0) {
        quitar_ultima_linea(&v->poema);
        actualizar_desde_datos(v, v->poema.datos, v->poema.largo, mostrar);
        return;
    }
    if (strncmp(linea, ".guardar ", 9) == 0) {
        const char *ruta = linea + 9;
        if (!ruta[0]) {
            if (mostrar) anunciar("Vivo: uso .guardar ruta\n");
            return;
        }
        if (escribir_archivo_atomico(ruta, v->poema.datos ? v->poema.datos : (const unsigned char *)"",
                                    v->poema.largo, 0644)) {
            if (mostrar) fprintf(stderr, "Vivo: no se pudo guardar %s\n", ruta);
        } else if (mostrar) printf("Vivo: guardado en %s\n", ruta);
        fflush(stdout);
        return;
    }
    if (linea[0] == '.' || linea[0] == ':') {
        if (mostrar) anunciar("Vivo: comando desconocido. Usá .limpiar .atras .guardar ruta .recargar .salir\n");
        return;
    }
    if (!permitir_edicion) {
        if (mostrar) anunciar("Vivo: editá el archivo; comandos: .recargar .salir\n");
        return;
    }
    buffer_agregar(&v->poema, linea, strlen(linea));
    buffer_poner(&v->poema, '\n');
    actualizar_desde_datos(v, v->poema.datos, v->poema.largo, mostrar);
}

typedef struct {
    char resto[2048];
    size_t largo;
    int eof;
} Lector;

static void atender_stdin(Vivo *v, Lector *lector, int *salir, int mostrar, int permitir_edicion) {
    if (*salir || lector->eof) return;
    struct pollfd pfd;
    pfd.fd = STDIN_FILENO;
    pfd.events = POLLIN | POLLHUP;
    pfd.revents = 0;
    int listo = poll(&pfd, 1, 0);
    if (listo <= 0) return;
    if (!(pfd.revents & (POLLIN | POLLHUP))) return;
    char trozo[512];
    ssize_t n = read(STDIN_FILENO, trozo, sizeof trozo);
    if (n < 0) {
        if (errno == EINTR || errno == EAGAIN) return;
        lector->eof = 1;
        return;
    }
    if (n == 0) {
        lector->eof = 1;
        if (lector->largo > 0) {
            lector->resto[lector->largo] = 0;
            procesar_linea(v, lector->resto, salir, mostrar, permitir_edicion);
            lector->largo = 0;
        }
        return;
    }
    for (ssize_t i = 0; i < n && !*salir; i++) {
        char c = trozo[i];
        if (c == '\n') {
            lector->resto[lector->largo] = 0;
            procesar_linea(v, lector->resto, salir, mostrar, permitir_edicion);
            lector->largo = 0;
        } else if (c != '\r' && lector->largo + 1 < sizeof lector->resto) {
            lector->resto[lector->largo++] = c;
        }
    }
}

static void dormir_ms(long ms) {
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

static int ejecutar_consola(Vivo *v, int hay_archivo, int mostrar) {
    Lector lector;
    memset(&lector, 0, sizeof lector);
    int salir = 0;
    revisar_archivo(v, mostrar);
    if (!hay_archivo && mostrar) {
        anunciar("Vivo: escribí versos y Enter. Comandos: .limpiar .atras .guardar ruta .salir\n> ");
    }
    while (!salir) {
        atender_stdin(v, &lector, &salir, mostrar, !hay_archivo);
        if (!hay_archivo && lector.eof) break;
        if (hay_archivo) revisar_archivo(v, mostrar);
        if (lector.eof && !isatty(STDIN_FILENO)) break;
        dormir_ms(100);
    }
    if (mostrar) printf("\n");
    return 0;
}

static int modo_prueba(Vivo *v, int hay_archivo, int mostrar) {
    if (hay_archivo) {
        revisar_archivo(v, mostrar);
        return v->valido ? 0 : 1;
    }
    char *linea = NULL;
    size_t capacidad = 0;
    int salir = 0;
    while (!salir) {
        ssize_t n = getline(&linea, &capacidad, stdin);
        if (n <= 0) break;
        procesar_linea(v, linea, &salir, mostrar, 1);
    }
    free(linea);
    return 0;
}

#ifdef USAR_SDL
typedef struct {
    unsigned char c;
    unsigned char f[7];
} Glifo;

static const Glifo GLIFOS[] = {
    { ' ', { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
    { '!', { 0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04 } },
    { '"', { 0x0A, 0x0A, 0x0A, 0x00, 0x00, 0x00, 0x00 } },
    { '#', { 0x0A, 0x0A, 0x1F, 0x0A, 0x1F, 0x0A, 0x0A } },
    { '$', { 0x04, 0x0F, 0x14, 0x0E, 0x05, 0x1E, 0x04 } },
    { '%', { 0x18, 0x19, 0x02, 0x04, 0x08, 0x13, 0x03 } },
    { '&', { 0x0C, 0x12, 0x14, 0x08, 0x15, 0x12, 0x0D } },
    { '\'', { 0x04, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00 } },
    { '(', { 0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02 } },
    { ')', { 0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08 } },
    { '*', { 0x00, 0x0A, 0x04, 0x1F, 0x04, 0x0A, 0x00 } },
    { '+', { 0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00 } },
    { ',', { 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x08 } },
    { '-', { 0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00 } },
    { '.', { 0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C } },
    { '/', { 0x01, 0x01, 0x02, 0x04, 0x08, 0x10, 0x10 } },
    { '0', { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E } },
    { '1', { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E } },
    { '2', { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F } },
    { '3', { 0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E } },
    { '4', { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 } },
    { '5', { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E } },
    { '6', { 0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E } },
    { '7', { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 } },
    { '8', { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E } },
    { '9', { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C } },
    { ':', { 0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00 } },
    { ';', { 0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x04, 0x08 } },
    { '<', { 0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02 } },
    { '=', { 0x00, 0x00, 0x1F, 0x00, 0x1F, 0x00, 0x00 } },
    { '>', { 0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08 } },
    { '?', { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04 } },
    { '@', { 0x0E, 0x11, 0x17, 0x15, 0x17, 0x10, 0x0E } },
    { 'A', { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } },
    { 'B', { 0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E } },
    { 'C', { 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E } },
    { 'D', { 0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C } },
    { 'E', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F } },
    { 'F', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 } },
    { 'G', { 0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F } },
    { 'H', { 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } },
    { 'I', { 0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E } },
    { 'J', { 0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C } },
    { 'K', { 0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11 } },
    { 'L', { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F } },
    { 'M', { 0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11 } },
    { 'N', { 0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11 } },
    { 'O', { 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
    { 'P', { 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10 } },
    { 'Q', { 0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D } },
    { 'R', { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 } },
    { 'S', { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E } },
    { 'T', { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 } },
    { 'U', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
    { 'V', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04 } },
    { 'W', { 0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11 } },
    { 'X', { 0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11 } },
    { 'Y', { 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04 } },
    { 'Z', { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F } },
    { '[', { 0x0E, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0E } },
    { '\\', { 0x10, 0x10, 0x08, 0x04, 0x02, 0x01, 0x01 } },
    { ']', { 0x0E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0E } },
    { '^', { 0x04, 0x0A, 0x11, 0x00, 0x00, 0x00, 0x00 } },
    { '_', { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F } },
    { '`', { 0x08, 0x04, 0x02, 0x00, 0x00, 0x00, 0x00 } },
    { 'a', { 0x00, 0x00, 0x0E, 0x01, 0x0F, 0x11, 0x0F } },
    { 'b', { 0x10, 0x10, 0x16, 0x19, 0x11, 0x11, 0x1E } },
    { 'c', { 0x00, 0x00, 0x0E, 0x10, 0x10, 0x11, 0x0E } },
    { 'd', { 0x01, 0x01, 0x0D, 0x13, 0x11, 0x11, 0x0F } },
    { 'e', { 0x00, 0x00, 0x0E, 0x11, 0x1F, 0x10, 0x0E } },
    { 'f', { 0x06, 0x09, 0x08, 0x1C, 0x08, 0x08, 0x08 } },
    { 'g', { 0x00, 0x0F, 0x11, 0x11, 0x0F, 0x01, 0x0E } },
    { 'h', { 0x10, 0x10, 0x16, 0x19, 0x11, 0x11, 0x11 } },
    { 'i', { 0x04, 0x00, 0x0C, 0x04, 0x04, 0x04, 0x0E } },
    { 'j', { 0x02, 0x00, 0x06, 0x02, 0x02, 0x12, 0x0C } },
    { 'k', { 0x10, 0x10, 0x12, 0x14, 0x18, 0x14, 0x12 } },
    { 'l', { 0x0C, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E } },
    { 'm', { 0x00, 0x00, 0x1A, 0x15, 0x15, 0x11, 0x11 } },
    { 'n', { 0x00, 0x00, 0x16, 0x19, 0x11, 0x11, 0x11 } },
    { 'o', { 0x00, 0x00, 0x0E, 0x11, 0x11, 0x11, 0x0E } },
    { 'p', { 0x00, 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10 } },
    { 'q', { 0x00, 0x0D, 0x13, 0x13, 0x0F, 0x01, 0x01 } },
    { 'r', { 0x00, 0x00, 0x16, 0x19, 0x10, 0x10, 0x10 } },
    { 's', { 0x00, 0x00, 0x0F, 0x10, 0x0E, 0x01, 0x1E } },
    { 't', { 0x08, 0x08, 0x1C, 0x08, 0x08, 0x09, 0x06 } },
    { 'u', { 0x00, 0x00, 0x11, 0x11, 0x11, 0x13, 0x0D } },
    { 'v', { 0x00, 0x00, 0x11, 0x11, 0x11, 0x0A, 0x04 } },
    { 'w', { 0x00, 0x00, 0x11, 0x11, 0x15, 0x15, 0x0A } },
    { 'x', { 0x00, 0x00, 0x11, 0x0A, 0x04, 0x0A, 0x11 } },
    { 'y', { 0x00, 0x11, 0x11, 0x11, 0x0F, 0x01, 0x0E } },
    { 'z', { 0x00, 0x00, 0x1F, 0x02, 0x04, 0x08, 0x1F } },
    { '{', { 0x02, 0x04, 0x04, 0x08, 0x04, 0x04, 0x02 } },
    { '|', { 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 } },
    { '}', { 0x08, 0x04, 0x04, 0x02, 0x04, 0x04, 0x08 } },
    { '~', { 0x00, 0x00, 0x08, 0x15, 0x02, 0x00, 0x00 } },
    { 0xA1, { 0x04, 0x00, 0x04, 0x04, 0x04, 0x04, 0x04 } },
    { 0xBF, { 0x04, 0x00, 0x04, 0x08, 0x10, 0x11, 0x0E } }
};

static int utf8_siguiente(const unsigned char *s, size_t n, size_t *pos, uint32_t *cp) {
    if (*pos >= n) return 0;
    unsigned char a = s[*pos];
    if (a < 0x80) { *cp = a; (*pos)++; return 1; }
    int extra;
    uint32_t valor;
    if ((a & 0xe0) == 0xc0) { valor = a & 0x1f; extra = 1; }
    else if ((a & 0xf0) == 0xe0) { valor = a & 0x0f; extra = 2; }
    else if ((a & 0xf8) == 0xf0) { valor = a & 0x07; extra = 3; }
    else { (*pos)++; return 0; }
    if (*pos + (size_t)extra >= n) { (*pos)++; return 0; }
    for (int i = 1; i <= extra; i++) {
        unsigned char b = s[*pos + (size_t)i];
        if ((b & 0xc0) != 0x80) { (*pos)++; return 0; }
        valor = (valor << 6) | (b & 0x3f);
    }
    *cp = valor;
    *pos += (size_t)extra + 1;
    return 1;
}

static uint32_t normalizar_cp(uint32_t cp, int *acento) {
    *acento = 0;
    switch (cp) {
        case 0xe1: *acento = 1; return 'a';
        case 0xe9: *acento = 1; return 'e';
        case 0xed: *acento = 1; return 'i';
        case 0xf3: *acento = 1; return 'o';
        case 0xfa: *acento = 1; return 'u';
        case 0xc1: *acento = 1; return 'A';
        case 0xc9: *acento = 1; return 'E';
        case 0xcd: *acento = 1; return 'I';
        case 0xd3: *acento = 1; return 'O';
        case 0xda: *acento = 1; return 'U';
        case 0xfc: *acento = 2; return 'u';
        case 0xdc: *acento = 2; return 'U';
        case 0xf1: *acento = 3; return 'n';
        case 0xd1: *acento = 3; return 'N';
        default: return cp;
    }
}

static const unsigned char *buscar_glifo(uint32_t cp) {
    for (size_t i = 0; i < sizeof GLIFOS / sizeof GLIFOS[0]; i++) {
        if (GLIFOS[i].c == cp) return GLIFOS[i].f;
    }
    return NULL;
}

static void dibujar_cp(SDL_Renderer *ren, uint32_t cp, int x, int y, int escala, int r, int g, int b) {
    int acento = 0;
    cp = normalizar_cp(cp, &acento);
    const unsigned char *f = buscar_glifo(cp);
    if (!f) f = buscar_glifo('?');
    if (!f) return;
    SDL_SetRenderDrawColor(ren, (Uint8)r, (Uint8)g, (Uint8)b, 255);
    for (int fila = 0; fila < 7; fila++) {
        for (int col = 0; col < 5; col++) {
            if (f[fila] & (1u << (4 - col))) {
                SDL_Rect rc = { x + col * escala, y + (fila + 2) * escala, escala, escala };
                SDL_RenderFillRect(ren, &rc);
            }
        }
    }
    if (acento == 1) {
        SDL_Rect a = { x + 3 * escala, y, escala, escala };
        SDL_Rect b = { x + 2 * escala, y + escala, escala, escala };
        SDL_RenderFillRect(ren, &a);
        SDL_RenderFillRect(ren, &b);
    } else if (acento == 2) {
        SDL_Rect a = { x + escala, y + escala, escala, escala };
        SDL_Rect b = { x + 3 * escala, y + escala, escala, escala };
        SDL_RenderFillRect(ren, &a);
        SDL_RenderFillRect(ren, &b);
    } else if (acento == 3) {
        SDL_Rect a = { x + escala, y + escala, 2 * escala, escala };
        SDL_Rect b = { x + 3 * escala, y, 2 * escala, escala };
        SDL_RenderFillRect(ren, &a);
        SDL_RenderFillRect(ren, &b);
    }
}

static int contar_lineas_visuales(const unsigned char *texto, size_t largo, int max_cols) {
    int lineas = 1, col = 0;
    size_t i = 0;
    while (i < largo) {
        uint32_t cp;
        if (!utf8_siguiente(texto, largo, &i, &cp)) continue;
        if (cp == '\n') { lineas++; col = 0; }
        else {
            if (col >= max_cols) { lineas++; col = 0; }
            col++;
        }
    }
    return lineas;
}

static void dibujar_parrafo(SDL_Renderer *ren, const unsigned char *texto, size_t largo,
                            int x, int y, int ancho, int alto, int escala,
                            int r, int g, int b, int cursor) {
    int cw = 6 * escala;
    int lh = 10 * escala;
    int max_cols = ancho / cw;
    if (max_cols < 1) max_cols = 1;
    int max_lineas = alto / lh;
    if (max_lineas < 1) max_lineas = 1;
    int total = contar_lineas_visuales(texto, largo, max_cols);
    int desde = total > max_lineas ? total - max_lineas : 0;
    int linea = 0, col = 0;
    int xcur = x;
    int ycur = y;
    size_t i = 0;
    while (i < largo) {
        uint32_t cp;
        if (!utf8_siguiente(texto, largo, &i, &cp)) continue;
        if (cp == '\n') {
            linea++;
            col = 0;
            xcur = x;
            ycur = y + (linea - desde) * lh;
            continue;
        }
        if (col >= max_cols) {
            linea++;
            col = 0;
            xcur = x;
            ycur = y + (linea - desde) * lh;
        }
        if (linea >= desde && linea < desde + max_lineas) {
            dibujar_cp(ren, cp, xcur, ycur, escala, r, g, b);
        }
        col++;
        xcur += cw;
    }
    if (cursor && linea >= desde && linea < desde + max_lineas) {
        if (col >= max_cols) {
            linea++;
            col = 0;
            xcur = x;
            ycur = y + (linea - desde) * lh;
        }
        if (linea >= desde && linea < desde + max_lineas) {
            SDL_SetRenderDrawColor(ren, 120, 230, 170, 255);
            SDL_Rect rc = { xcur, ycur + 2 * escala, escala, 7 * escala };
            SDL_RenderFillRect(ren, &rc);
        }
    }
}

static void rellenar_panel(SDL_Renderer *ren, int x, int y, int w, int h, int r, int g, int b) {
    SDL_SetRenderDrawColor(ren, (Uint8)r, (Uint8)g, (Uint8)b, 255);
    SDL_Rect rc = { x, y, w, h };
    SDL_RenderFillRect(ren, &rc);
}

static void agregar_texto_editor(Vivo *v, const char *texto) {
    if (!texto || !texto[0]) return;
    size_t l = strlen(texto);
    if (v->poema.largo > 65536) return;
    if (v->poema.largo + l > 65536) l = 65536 - v->poema.largo;
    buffer_agregar(&v->poema, texto, l);
}

static void borrar_ultimo_utf8(Vivo *v) {
    if (v->poema.largo == 0) return;
    size_t i = v->poema.largo - 1;
    while (i > 0 && (v->poema.datos[i] & 0xc0) == 0x80) i--;
    v->poema.largo = i;
}

static int ejecutar_gui(Vivo *v, int hay_archivo, int auto_cierre) {
    (void)hay_archivo;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        return ejecutar_consola(v, 1, 1);
    }
    int audio_ok = SDL_InitSubSystem(SDL_INIT_AUDIO) == 0;
    const int W = 1120, H = 640;
    const int PANEL_IZQ = 520;
    const int BARRA_H = 32;
    SDL_Window *win = SDL_CreateWindow("Prosodia · vivo · GUI", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       W, H, SDL_WINDOW_SHOWN);
    SDL_Renderer *ren = win ? SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC) : NULL;
    if (win && !ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!win || !ren) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        if (ren) SDL_DestroyRenderer(ren);
        if (win) SDL_DestroyWindow(win);
        SDL_Quit();
        return ejecutar_consola(v, 1, 1);
    }
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING,
                                         ESCENA_ANCHO, ESCENA_ALTO);
    unsigned char *fb = malloc((size_t)ESCENA_ANCHO * ESCENA_ALTO * 3);
    if (!tex || !fb) {
        free(fb);
        if (tex) SDL_DestroyTexture(tex);
        SDL_DestroyRenderer(ren);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_AudioDeviceID audio = 0;
    if (audio_ok) {
        SDL_AudioSpec want, have;
        memset(&want, 0, sizeof want);
        want.freq = 44100;
        want.format = AUDIO_S16SYS;
        want.channels = 1;
        want.samples = 4096;
        audio = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
        if (audio) SDL_PauseAudioDevice(audio, 0);
    }
    unsigned char bloque[2048 * 2];
    double audio_t = 0.0;
    unsigned long version_audio = (unsigned long)-1;
    int salir = 0;
    int cursor_visible = 1;
    int mostrar_ayuda = 0;
    Uint32 inicio = SDL_GetTicks();
    Uint32 ultimo_parpadeo = inicio;
    SDL_StartTextInput();
    if (v->poema.largo == 0) actualizar_desde_datos(v, NULL, 0, 0);
    SDL_Rect boton_ayuda = { W - 38, H - BARRA_H + 4, 28, 24 };
    while (!salir) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) {
                salir = 1;
            } else if (ev.type == SDL_MOUSEBUTTONDOWN) {
                if (ev.button.button == SDL_BUTTON_LEFT) {
                    int mx = ev.button.x, my = ev.button.y;
                    if (mx >= boton_ayuda.x && mx < boton_ayuda.x + boton_ayuda.w &&
                        my >= boton_ayuda.y && my < boton_ayuda.y + boton_ayuda.h) {
                        mostrar_ayuda = !mostrar_ayuda;
                    } else if (mostrar_ayuda) {
                        mostrar_ayuda = 0;
                    }
                }
            } else if (ev.type == SDL_TEXTINPUT) {
                if (!mostrar_ayuda) {
                    agregar_texto_editor(v, ev.text.text);
                    actualizar_desde_datos(v, v->poema.datos, v->poema.largo, 0);
                }
            } else if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode sym = ev.key.keysym.sym;
                Uint16 mod = ev.key.keysym.mod;
                if (sym == SDLK_ESCAPE) {
                    if (mostrar_ayuda) mostrar_ayuda = 0;
                    else salir = 1;
                } else if (sym == SDLK_F1 || (sym == SDLK_SLASH && (mod & KMOD_SHIFT))) {
                    mostrar_ayuda = !mostrar_ayuda;
                } else if (mostrar_ayuda) {
                    continue;
                } else if (sym == SDLK_RETURN || sym == SDLK_KP_ENTER) {
                    buffer_poner(&v->poema, '\n');
                    actualizar_desde_datos(v, v->poema.datos, v->poema.largo, 0);
                } else if (sym == SDLK_BACKSPACE) {
                    borrar_ultimo_utf8(v);
                    actualizar_desde_datos(v, v->poema.datos, v->poema.largo, 0);
                } else if (sym == SDLK_TAB) {
                    agregar_texto_editor(v, "  ");
                    actualizar_desde_datos(v, v->poema.datos, v->poema.largo, 0);
                } else if ((mod & KMOD_CTRL) && sym == SDLK_l) {
                    v->poema.largo = 0;
                    actualizar_desde_datos(v, NULL, 0, 0);
                } else if ((mod & KMOD_CTRL) && sym == SDLK_v) {
                    char *portapapeles = SDL_GetClipboardText();
                    if (portapapeles) {
                        agregar_texto_editor(v, portapapeles);
                        SDL_free(portapapeles);
                        actualizar_desde_datos(v, v->poema.datos, v->poema.largo, 0);
                    }
                } else if ((mod & KMOD_CTRL) && sym == SDLK_s) {
                    if (v->archivo) {
                        if (escribir_archivo_atomico(v->archivo, v->poema.datos ? v->poema.datos : (const unsigned char *)"",
                                                    v->poema.largo, 0644) == 0) {
                            snprintf(v->estado, sizeof v->estado, "Guardado en %s", v->archivo);
                        } else {
                            snprintf(v->estado, sizeof v->estado, "No se pudo guardar %s", v->archivo);
                        }
                    } else {
                        snprintf(v->estado, sizeof v->estado, "Usá prosodia vivo archivo.prs para guardar");
                    }
                }
            }
        }
        Uint32 ahora = SDL_GetTicks();
        if (auto_cierre > 0 && (int)(ahora - inicio) >= auto_cierre) salir = 1;
        if (ahora - ultimo_parpadeo >= 500) {
            ultimo_parpadeo = ahora;
            cursor_visible = !cursor_visible;
        }
        if (v->version != version_audio) {
            version_audio = v->version;
            audio_t = 0.0;
            if (audio) SDL_ClearQueuedAudio(audio);
        }
        if (audio && v->valido && v->mundo.cantidad_entidades > 0) {
            int guard = 0;
            while (SDL_GetQueuedAudioSize(audio) < 8192 && guard++ < 4) {
                if (escena_audio_tramo(&v->mundo, bloque, 2048, audio_t) != 0) break;
                SDL_QueueAudio(audio, bloque, 2048 * 2);
                audio_t += 2048.0 / 44100.0;
            }
        }
        rellenar_panel(ren, 0, 0, W, H, 10, 12, 18);
        rellenar_panel(ren, 0, 0, PANEL_IZQ, H - BARRA_H, 17, 21, 31);
        rellenar_panel(ren, PANEL_IZQ, 0, 2, H - BARRA_H, 55, 70, 95);
        rellenar_panel(ren, PANEL_IZQ + 2, 0, W - PANEL_IZQ - 2, H - BARRA_H, 7, 9, 15);
        rellenar_panel(ren, 0, H - BARRA_H, W, BARRA_H, 24, 30, 44);
        const unsigned char *texto_editor = v->poema.largo ? v->poema.datos : (const unsigned char *)"";
        dibujar_parrafo(ren, texto_editor, v->poema.largo, 14, 14, PANEL_IZQ - 28, H - BARRA_H - 28,
                        2, 226, 232, 242, cursor_visible);
        int px = PANEL_IZQ + 2;
        int dw = W - px;
        int dh = H - BARRA_H;
        if (v->valido && v->mundo.cantidad_entidades > 0) {
            double tiempo = (double)(ahora - inicio) / 1000.0;
            if (escena_cuadro_tiempo(&v->mundo, tiempo, fb) == 0) {
                SDL_UpdateTexture(tex, NULL, fb, ESCENA_ANCHO * 3);
                SDL_Rect dst = { px, 0, dw, dh };
                SDL_RenderCopy(ren, tex, NULL, &dst);
            }
        } else {
            rellenar_panel(ren, px, 0, dw, dh, 7, 9, 15);
        }
        char barra[640];
        if (v->poema.largo == 0) {
            snprintf(barra, sizeof barra, "0 versos · 0 entidades · 0 acciones · 0.0 ms");
        } else if (v->ultimo_ok) {
            snprintf(barra, sizeof barra, "%d versos · %d entidades · %d acciones · %.1f ms",
                     v->nversos, v->nentidades, v->nacciones, v->ultimo_ms);
        } else {
            snprintf(barra, sizeof barra, "%s", v->estado);
        }
        int cr = v->ultimo_ok ? 135 : 255;
        int cg = v->ultimo_ok ? 215 : 125;
        int cb = v->ultimo_ok ? 175 : 125;
        dibujar_parrafo(ren, (const unsigned char *)barra, strlen(barra), 12, H - BARRA_H + 8,
                        W - 60, BARRA_H - 10, 1, cr, cg, cb, 0);
        rellenar_panel(ren, boton_ayuda.x, boton_ayuda.y, boton_ayuda.w, boton_ayuda.h, 34, 44, 64);
        SDL_SetRenderDrawColor(ren, 80, 110, 150, 255);
        SDL_RenderDrawRect(ren, &boton_ayuda);
        dibujar_cp(ren, '?', boton_ayuda.x + 8, boton_ayuda.y + 3, 2, 190, 215, 240);
        if (mostrar_ayuda) {
            int bx = W / 2 - 280, by = H / 2 - 180, bw = 560, bh = 360;
            rellenar_panel(ren, bx, by, bw, bh, 20, 25, 38);
            SDL_SetRenderDrawColor(ren, 90, 120, 165, 255);
            SDL_Rect br = { bx, by, bw, bh };
            SDL_RenderDrawRect(ren, &br);
            const char *ayuda =
                "ATAJOS\n\n"
                "Enter        compila el poema\n"
                "Backspace    borra\n"
                "Tab          inserta espacios\n"
                "Ctrl+L       limpia\n"
                "Ctrl+V       pega\n"
                "Ctrl+S       guarda\n"
                "Esc          sale\n\n"
                "? o botón ?  muestra u oculta esta ayuda";
            dibujar_parrafo(ren, (const unsigned char *)ayuda, strlen(ayuda), bx + 28, by + 24,
                            bw - 56, bh - 48, 2, 210, 224, 242, 0);
        }
        SDL_RenderPresent(ren);
        SDL_Delay(16);
    }
    SDL_StopTextInput();
    free(fb);
    if (audio) SDL_CloseAudioDevice(audio);
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
#endif

int main(int argc, char **argv) {
    const char *archivo = NULL;
    const char *carpeta = NULL;
    int prueba = 0;
    int auto_cierre = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--prueba") == 0) {
            prueba = 1;
        } else if (strcmp(argv[i], "--auto-cierre") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Falta milisegundos después de --auto-cierre.\n");
                return 2;
            }
            auto_cierre = atoi(argv[++i]);
            if (auto_cierre <= 0) auto_cierre = 1;
        } else if (strcmp(argv[i], "--salida") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Falta la carpeta después de --salida.\n");
                return 2;
            }
            carpeta = argv[++i];
        } else if (strcmp(argv[i], "--ayuda") == 0 || strcmp(argv[i], "-h") == 0) {
            printf("Uso: prosodia vivo [archivo.prs] [--salida carpeta] [--prueba] [--auto-cierre ms]\n");
            printf("Con ventana SDL: editor de poema a la izquierda y resultado en vivo a la derecha.\n");
            printf("Enter compila, Ctrl+L limpia, Ctrl+S guarda, Ctrl+V pega, Esc sale.\n");
            return 0;
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "Opción desconocida: %s\n", argv[i]);
            return 2;
        } else if (!archivo) {
            archivo = argv[i];
        } else {
            fprintf(stderr, "Sobra el argumento: %s\n", argv[i]);
            return 2;
        }
    }
    char raiz[PATH_MAX];
    obtener_raiz(raiz, sizeof raiz);
    Diccionario dic;
    if (cargar_diccionario(raiz, &dic)) {
        fprintf(stderr, "No se pudo cargar el léxico en %s/diccionarios/lexico.bin\n", raiz);
        return 1;
    }
    Vivo v;
    memset(&v, 0, sizeof v);
    v.archivo = archivo;
    v.carpeta = carpeta;
    v.dic = &dic;
    int usar_sdl = 0;
#ifdef USAR_SDL
    const char *disp = getenv("DISPLAY");
    const char *way = getenv("WAYLAND_DISPLAY");
    if ((disp && disp[0]) || (way && way[0])) usar_sdl = 1;
#endif
    if (prueba) {
        int rc = modo_prueba(&v, archivo != NULL, 1);
        buffer_liberar(&v.poema);
        liberar_diccionario(&dic);
        return rc;
    }
    if (!usar_sdl && !carpeta) v.carpeta = "salida/vivo";
    int rc;
#ifdef USAR_SDL
    if (usar_sdl) {
        if (archivo) {
            Buffer datos = {0};
            if (leer_archivo(archivo, &datos) == 0) {
                buffer_agregar(&v.poema, datos.datos, datos.largo);
                buffer_liberar(&datos);
                if (v.poema.largo > 0) actualizar_desde_datos(&v, v.poema.datos, v.poema.largo, 0);
            } else {
                buffer_liberar(&datos);
                fprintf(stderr, "Vivo: no se pudo leer %s; empezando con editor vacío.\n", archivo);
                v.ultimo_ok = 0;
                snprintf(v.estado, sizeof v.estado, "No se pudo leer %s", archivo);
            }
        }
        rc = ejecutar_gui(&v, archivo != NULL, auto_cierre);
    }
    else rc = ejecutar_consola(&v, archivo != NULL, 1);
#else
    (void)auto_cierre;
    rc = ejecutar_consola(&v, archivo != NULL, 1);
#endif
    buffer_liberar(&v.poema);
    liberar_diccionario(&dic);
    return rc;
}
