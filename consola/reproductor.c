#include "mundo.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef USAR_SDL
#include <SDL2/SDL.h>
#endif

static int cargar_plan_embebido(Mundo *m) {
    Buffer propio = {0};
    if (leer_archivo("/proc/self/exe", &propio) || propio.largo < 16) {
        buffer_liberar(&propio);
        return -1;
    }
    const char magia[9] = "PRSPLAN1";
    if (memcmp(propio.datos + propio.largo - 16, magia, 8) != 0) {
        buffer_liberar(&propio);
        return -1;
    }
    uint64_t len;
    memcpy(&len, propio.datos + propio.largo - 8, sizeof len);
    if (len > propio.largo || propio.largo - 16 < len) {
        buffer_liberar(&propio);
        return -1;
    }
    int ok = deserializar_mundo(propio.datos + propio.largo - 16 - len, (size_t)len, m);
    buffer_liberar(&propio);
    return ok;
}

static void pintar_circulo(unsigned char *fb, double cx, double cy, double radio, int r, int g, int b) {
    int ancho = ESCENA_ANCHO, alto = ESCENA_ALTO;
    int rx = (int)radio + 1;
    for (int dy = -rx; dy <= rx; dy++) {
        for (int dx = -rx; dx <= rx; dx++) {
            if (dx * dx + dy * dy > radio * radio) continue;
            int x = (int)cx + dx, y = (int)cy + dy;
            if (x < 0 || y < 0 || x >= ancho || y >= alto) continue;
            unsigned char *p = fb + ((size_t)y * ancho + (size_t)x) * 3;
            p[0] = (unsigned char)r; p[1] = (unsigned char)g; p[2] = (unsigned char)b;
        }
    }
}

#ifdef USAR_SDL
static void pintar_rect(unsigned char *fb, int x, int y, int w, int h, int r, int g, int b) {
    int ancho = ESCENA_ANCHO, alto = ESCENA_ALTO;
    for (int py = y; py < y + h; py++) {
        for (int px = x; px < x + w; px++) {
            if (px < 0 || py < 0 || px >= ancho || py >= alto) continue;
            unsigned char *p = fb + ((size_t)py * ancho + (size_t)px) * 3;
            p[0] = (unsigned char)r; p[1] = (unsigned char)g; p[2] = (unsigned char)b;
        }
    }
}
#endif

#ifdef USAR_SDL
static int ejecutar_ventana(const Mundo *m, int auto_cierre, int juego) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        return 1;
    }
    int audio_ok = SDL_InitSubSystem(SDL_INIT_AUDIO) == 0;
    int ancho = ESCENA_ANCHO, alto = ESCENA_ALTO;
    SDL_Window *win = SDL_CreateWindow(juego ? "Prosodia · Ecos" : "Prosodia", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       ancho * 4, alto * 4, SDL_WINDOW_SHOWN);
    SDL_Renderer *ren = win ? SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC) : NULL;
    if (win && !ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!win || !ren) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        if (ren) SDL_DestroyRenderer(ren);
        if (win) SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, ancho, alto);
    if (!tex) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        SDL_DestroyRenderer(ren);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_AudioDeviceID audio = 0;
    unsigned char *pcm = malloc((size_t)m->muestras * 2);
    int pcm_listo = 0;
    if (pcm && escena_audio(m, pcm) == 0) pcm_listo = 1;
    if (pcm_listo && audio_ok) {
        SDL_AudioSpec want, have;
        memset(&want, 0, sizeof want);
        want.freq = 44100;
        want.format = AUDIO_S16SYS;
        want.channels = 1;
        want.samples = 4096;
        audio = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
        if (audio) {
            SDL_QueueAudio(audio, pcm, (uint32_t)(m->muestras * 2));
            SDL_PauseAudioDevice(audio, 0);
        }
    }
    unsigned char *fb = malloc((size_t)ancho * alto * 3);
    if (!fb) {
        free(pcm);
        if (audio) SDL_CloseAudioDevice(audio);
        SDL_DestroyTexture(tex);
        SDL_DestroyRenderer(ren);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    double px = 0.5, py = 0.5;
    int recogidos = 0, total = m->cantidad_entidades;
    if (total > 48) total = 48;
    int coleccion[48];
    memset(coleccion, 0, sizeof coleccion);
    int activo = 1, cuadro = 0;
    Uint32 inicio = SDL_GetTicks();
    while (activo) {
        SDL_Event ev;
        int izq = 0, der = 0, arr = 0, aba = 0;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) activo = 0;
            else if (ev.type == SDL_KEYDOWN) {
                if (ev.key.keysym.sym == SDLK_ESCAPE) activo = 0;
                if (ev.key.keysym.sym == SDLK_SPACE) { px = 0.5; py = 0.5; recogidos = 0; memset(coleccion, 0, sizeof coleccion); }
            }
        }
        const Uint8 *teclas = SDL_GetKeyboardState(NULL);
        izq = teclas[SDL_SCANCODE_LEFT] || teclas[SDL_SCANCODE_A];
        der = teclas[SDL_SCANCODE_RIGHT] || teclas[SDL_SCANCODE_D];
        arr = teclas[SDL_SCANCODE_UP] || teclas[SDL_SCANCODE_W];
        aba = teclas[SDL_SCANCODE_DOWN] || teclas[SDL_SCANCODE_S];
        if (juego) {
            double v = 0.02;
            px += (der - izq) * v;
            py += (aba - arr) * v;
            if (px < 0.04) px = 0.04;
            if (px > 0.96) px = 0.96;
            if (py < 0.06) py = 0.06;
            if (py > 0.94) py = 0.94;
            for (int i = 0; i < m->cantidad_entidades && i < 48; i++) {
                if (coleccion[i]) continue;
                double ex = m->entidades[i].x, ey = m->entidades[i].y;
                double dx = px - ex, dy = py - ey;
                if (dx * dx + dy * dy < 0.008) { coleccion[i] = 1; recogidos++; }
            }
        }
        if (escena_cuadro(m, cuadro, fb) != 0) break;
        if (juego) {
            for (int i = 0; i < m->cantidad_entidades && i < 48; i++) {
                if (coleccion[i]) continue;
                int x = (int)(m->entidades[i].x * ancho), y = (int)(m->entidades[i].y * alto);
                pintar_circulo(fb, x, y, 4, (int)m->entidades[i].color[0], (int)m->entidades[i].color[1], (int)m->entidades[i].color[2]);
            }
            pintar_circulo(fb, px * ancho, py * alto, 3.5, 255, 245, 190);
            pintar_rect(fb, 4, 4, (int)((double)recogidos / (total > 0 ? total : 1) * 40), 3, 120, 230, 170);
            if (recogidos >= total && total > 0) {
                pintar_rect(fb, 0, 0, ancho, 2, 255, 220, 110);
                pintar_rect(fb, 0, alto - 2, ancho, 2, 255, 220, 110);
                pintar_rect(fb, 0, 0, 2, alto, 255, 220, 110);
                pintar_rect(fb, ancho - 2, 0, 2, alto, 255, 220, 110);
            }
        }
        if (audio && pcm_listo && SDL_GetQueuedAudioSize(audio) == 0) {
            SDL_QueueAudio(audio, pcm, (uint32_t)(m->muestras * 2));
        }
        SDL_UpdateTexture(tex, NULL, fb, ancho * 3);
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);
        SDL_RenderPresent(ren);
        cuadro++;
        if (auto_cierre && SDL_GetTicks() - inicio > 120) activo = 0;
        SDL_Delay(16);
    }
    free(fb);
    free(pcm);
    if (audio) SDL_CloseAudioDevice(audio);
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
#endif

static int ejecutar_offline(const Mundo *m, const char *carpeta) {
    ResultadoMundo r;
    if (ejecutar_mundo(m, carpeta, "escena", 1, &r)) return 1;
    printf("Escena %s/escena: %d cuadros (%dx%d), %d muestras de audio\n", carpeta, r.cuadros, r.ancho, r.alto, r.muestras);
    printf("Plan SHA-256: %s\n", m->hash);
    printf("Cuadros SHA-256: %s\n", r.hash_cuadros);
    printf("Audio SHA-256: %s\n", r.hash_audio);
    return 0;
}

static int ejecutar_juego_prueba(const Mundo *m) {
    unsigned char *fb = malloc((size_t)ESCENA_ANCHO * ESCENA_ALTO * 3);
    if (!fb) return 1;
    double px = 0.5, py = 0.5;
    int recogidos = 0, total = m->cantidad_entidades > 48 ? 48 : m->cantidad_entidades;
    int coleccion[48];
    memset(coleccion, 0, sizeof coleccion);
    Buffer todo = {0};
    for (int paso = 0; paso < 240; paso++) {
        int objetivo = -1;
        for (int i = 0; i < m->cantidad_entidades && i < 48; i++) if (!coleccion[i]) { objetivo = i; break; }
        if (objetivo >= 0) {
            double dx = m->entidades[objetivo].x - px, dy = m->entidades[objetivo].y - py;
            double l = sqrt(dx * dx + dy * dy);
            if (l > 0.001) { px += dx / l * 0.01; py += dy / l * 0.01; }
            if (l < 0.03) { coleccion[objetivo] = 1; recogidos++; }
        }
        if (escena_cuadro(m, paso, fb) != 0) { buffer_liberar(&todo); free(fb); return 1; }
        pintar_circulo(fb, px * ESCENA_ANCHO, py * ESCENA_ALTO, 3.5, 255, 245, 190);
        if (paso % 12 == 0 && buffer_agregar(&todo, fb, (size_t)ESCENA_ANCHO * ESCENA_ALTO * 3)) {
            buffer_liberar(&todo);
            free(fb);
            return 1;
        }
    }
    char hex[65];
    sha256_hex(todo.datos, todo.largo, hex);
    printf("Juego: entidades=%d recogidos=%d/%d pasos=240 hash=%s\n", total, recogidos, total, hex);
    buffer_liberar(&todo);
    free(fb);
    return 0;
}

int main(int argc, char **argv) {
    Mundo m;
    if (cargar_plan_embebido(&m)) {
        fprintf(stderr, "No hay un plan Prosodia embebido en este ejecutable.\n");
        return 1;
    }
    if (argc > 1 && strcmp(argv[1], "--version") == 0) {
        printf("reproductor Prosodia · %d entidades, %d acciones\n", m.cantidad_entidades, m.cantidad_reglas);
        return 0;
    }
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--offline") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Falta la carpeta después de --offline.\n");
                return 2;
            }
            return ejecutar_offline(&m, argv[i + 1]);
        }
        if (strcmp(argv[i], "--juego-prueba") == 0) return ejecutar_juego_prueba(&m);
        if (strcmp(argv[i], "--ventana") == 0 || strcmp(argv[i], "--ventana-prueba") == 0) {
#ifdef USAR_SDL
            return ejecutar_ventana(&m, strcmp(argv[i], "--ventana-prueba") == 0, 0);
#else
            fprintf(stderr, "Este binario se construyó sin SDL2.\n");
            return 1;
#endif
        }
        if (strcmp(argv[i], "--juego") == 0 || strcmp(argv[i], "--juego-ventana-prueba") == 0) {
#ifdef USAR_SDL
            return ejecutar_ventana(&m, strcmp(argv[i], "--juego-ventana-prueba") == 0, 1);
#else
            fprintf(stderr, "Este binario se construyó sin SDL2.\n");
            return 1;
#endif
        }
        fprintf(stderr, "Opción desconocida: %s\n", argv[i]);
        return 2;
    }
#ifdef USAR_SDL
    const char *disp = getenv("DISPLAY");
    const char *way = getenv("WAYLAND_DISPLAY");
    if ((disp && disp[0]) || (way && way[0])) return ejecutar_ventana(&m, 0, 0);
#endif
    return ejecutar_offline(&m, "salida");
}
