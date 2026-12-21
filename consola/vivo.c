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
} Vivo;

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
        v->version++;
        if (mostrar) anunciar("Vivo: poema vacío.\n");
        return 0;
    }
    Mundo nuevo;
    Diagnostico d;
    memset(&d, 0, sizeof d);
    if (analizar_mundo(datos, largo, v->dic, &nuevo, &d)) {
        if (mostrar) {
            fprintf(stderr, "Vivo: %d:%d: %s: %s\n", d.linea, d.columna, d.codigo, d.ayuda);
            fflush(stderr);
        }
        return -1;
    }
    v->mundo = nuevo;
    v->valido = 1;
    v->version++;
    if (mostrar) {
        printf("Vivo: %d versos, %d entidades, %d acciones · plan %s\n",
               nuevo.versos, nuevo.cantidad_entidades, nuevo.cantidad_reglas, nuevo.hash);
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
static void reconstruir_audio(Vivo *v, unsigned char **pcm, size_t *pcm_largo, SDL_AudioDeviceID audio) {
    free(*pcm);
    *pcm = NULL;
    *pcm_largo = 0;
    if (!v->valido) return;
    size_t bytes = (size_t)v->mundo.muestras * 2;
    unsigned char *nuevo = malloc(bytes);
    if (!nuevo || escena_audio(&v->mundo, nuevo) != 0) {
        free(nuevo);
        return;
    }
    *pcm = nuevo;
    *pcm_largo = bytes;
    if (audio) {
        SDL_ClearQueuedAudio(audio);
        SDL_QueueAudio(audio, nuevo, (Uint32)bytes);
    }
}

static int ejecutar_sdl(Vivo *v, int hay_archivo, int mostrar) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        return ejecutar_consola(v, hay_archivo, mostrar);
    }
    int audio_ok = SDL_InitSubSystem(SDL_INIT_AUDIO) == 0;
    int ancho = ESCENA_ANCHO, alto = ESCENA_ALTO;
    SDL_Window *win = SDL_CreateWindow("Prosodia · vivo", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       ancho * 4, alto * 4, SDL_WINDOW_SHOWN);
    SDL_Renderer *ren = win ? SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC) : NULL;
    if (win && !ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!win || !ren) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        if (ren) SDL_DestroyRenderer(ren);
        if (win) SDL_DestroyWindow(win);
        SDL_Quit();
        return ejecutar_consola(v, hay_archivo, mostrar);
    }
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, ancho, alto);
    unsigned char *fb = malloc((size_t)ancho * alto * 3);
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
    unsigned char *pcm = NULL;
    size_t pcm_largo = 0;
    unsigned long version_audio = (unsigned long)-1;
    Lector lector;
    memset(&lector, 0, sizeof lector);
    int salir = 0;
    int cuadro = 0;
    Uint32 ultima_revision = 0;
    revisar_archivo(v, mostrar);
    if (!hay_archivo && mostrar) {
        anunciar("Vivo: escribí versos y Enter en la terminal. Comandos: .limpiar .atras .guardar ruta .salir\n> ");
    }
    while (!salir) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) salir = 1;
            else if (ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE) salir = 1;
        }
        Uint32 ahora = SDL_GetTicks();
        if (hay_archivo && ahora - ultima_revision >= 100) {
            ultima_revision = ahora;
            revisar_archivo(v, mostrar);
        }
        atender_stdin(v, &lector, &salir, mostrar, !hay_archivo);
        if (lector.eof && !hay_archivo && !isatty(STDIN_FILENO)) salir = 1;
        if (v->version != version_audio) {
            version_audio = v->version;
            reconstruir_audio(v, &pcm, &pcm_largo, audio);
        }
        if (v->valido) {
            if (escena_cuadro(&v->mundo, cuadro % (v->mundo.cuadros > 0 ? v->mundo.cuadros : 1), fb) != 0) {
                memset(fb, 8, (size_t)ancho * alto * 3);
            }
        } else {
            memset(fb, 8, (size_t)ancho * alto * 3);
        }
        if (audio && pcm && pcm_largo && SDL_GetQueuedAudioSize(audio) == 0) {
            SDL_QueueAudio(audio, pcm, (Uint32)pcm_largo);
        }
        SDL_UpdateTexture(tex, NULL, fb, ancho * 3);
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);
        SDL_RenderPresent(ren);
        cuadro++;
        SDL_Delay(16);
    }
    free(pcm);
    free(fb);
    if (audio) SDL_CloseAudioDevice(audio);
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    if (mostrar) printf("\n");
    return 0;
}
#endif

int main(int argc, char **argv) {
    const char *archivo = NULL;
    const char *carpeta = NULL;
    int prueba = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--prueba") == 0) {
            prueba = 1;
        } else if (strcmp(argv[i], "--salida") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Falta la carpeta después de --salida.\n");
                return 2;
            }
            carpeta = argv[++i];
        } else if (strcmp(argv[i], "--ayuda") == 0 || strcmp(argv[i], "-h") == 0) {
            printf("Uso: prosodia vivo [archivo.prs] [--salida carpeta] [--prueba]\n");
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
    if (usar_sdl) rc = ejecutar_sdl(&v, archivo != NULL, 1);
    else rc = ejecutar_consola(&v, archivo != NULL, 1);
#else
    rc = ejecutar_consola(&v, archivo != NULL, 1);
#endif
    buffer_liberar(&v.poema);
    liberar_diccionario(&dic);
    return rc;
}
