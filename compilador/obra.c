#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

typedef struct {
    char texto[128];
    int dominio;
    int plural;
    int verbo;
    int adjetivo;
    int fuerza;
} Rasgo;

enum {
    DOMINIO_NADA = 0,
    DOMINIO_AGUA,
    DOMINIO_FUEGO,
    DOMINIO_AIRE,
    DOMINIO_TIERRA,
    DOMINIO_LUZ,
    DOMINIO_SOMBRA,
    DOMINIO_CUERPO,
    DOMINIO_EMOCION,
    DOMINIO_MOVIMIENTO,
    DOMINIO_TIEMPO,
    DOMINIO_SONIDO,
    DOMINIO_FORMA,
    DOMINIO_VIDA,
    DOMINIO_MUERTE
};

static unsigned char lienzo[256][256][3];

static int tiene(const char *s, const char *aguja) {
    return strstr(s, aguja) != NULL;
}

static int termina_con(const char *s, const char *suf) {
    size_t ls = strlen(s), lf = strlen(suf);
    if (lf > ls) return 0;
    return strcmp(s + ls - lf, suf) == 0;
}

static void limpiar(void) {
    int y, x;
    for (y = 0; y < 256; y++) {
        for (x = 0; x < 256; x++) {
            lienzo[y][x][0] = 10;
            lienzo[y][x][1] = 12;
            lienzo[y][x][2] = 20;
        }
    }
}

static void poner(int x, int y, int r, int g, int b, int a) {
    if (x < 0 || x >= 256 || y < 0 || y >= 256) return;
    lienzo[y][x][0] = (unsigned char)((lienzo[y][x][0] * (100 - a) + r * a) / 100);
    lienzo[y][x][1] = (unsigned char)((lienzo[y][x][1] * (100 - a) + g * a) / 100);
    lienzo[y][x][2] = (unsigned char)((lienzo[y][x][2] * (100 - a) + b * a) / 100);
}

static void circulo(int cx, int cy, int radio, int r, int g, int b, int a) {
    int y, x;
    for (y = cy - radio; y <= cy + radio; y++) {
        for (x = cx - radio; x <= cx + radio; x++) {
            int dx = x - cx;
            int dy = y - cy;
            if (dx * dx + dy * dy <= radio * radio) poner(x, y, r, g, b, a);
        }
    }
}

static void linea(int x0, int y0, int x1, int y1, int r, int g, int b, int a) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        poner(x0, y0, r, g, b, a);
        if (x0 == x1 && y0 == y1) break;
        {
            int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x0 += sx; }
            if (e2 <= dx) { err += dx; y0 += sy; }
        }
    }
}

static uint32_t hash_texto(const char *s) {
    uint32_t h = 2166136261u;
    while (*s) {
        unsigned char c = (unsigned char)*s++;
        if (c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
        h ^= c;
        h *= 16777619u;
    }
    return h;
}

static void copiar_palabra(const char *s, size_t n, char *salida) {
    size_t i, j = 0;
    for (i = 0; i < n && j + 1 < 128; i++) {
        unsigned char c = (unsigned char)s[i];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c >= 128) {
            if (c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
            salida[j++] = (char)c;
        }
    }
    salida[j] = 0;
}

static int clasificar_dominio(const char *p) {
    if (tiene(p, "mar") || tiene(p, "agua") || tiene(p, "rio") || tiene(p, "río") || tiene(p, "ola") || tiene(p, "lluv") || tiene(p, "oce") || tiene(p, "lag") || tiene(p, "naveg") || tiene(p, "barc") || tiene(p, "pez") || tiene(p, "orilla") || tiene(p, "espuma")) return DOMINIO_AGUA;
    if (tiene(p, "fuego") || tiene(p, "llama") || tiene(p, "ard") || tiene(p, "bras") || tiene(p, "incend") || tiene(p, "ceniza") || tiene(p, "humo")) return DOMINIO_FUEGO;
    if (tiene(p, "aire") || tiene(p, "viento") || tiene(p, "sop") || tiene(p, "cielo") || tiene(p, "nube") || tiene(p, "vuela") || tiene(p, "alas") || tiene(p, "pajaro") || tiene(p, "pájaro")) return DOMINIO_AIRE;
    if (tiene(p, "tierra") || tiene(p, "piedra") || tiene(p, "mont") || tiene(p, "barro") || tiene(p, "polv") || tiene(p, "raiz") || tiene(p, "raíz") || tiene(p, "arbol") || tiene(p, "árbol") || tiene(p, "bosque") || tiene(p, "flor") || tiene(p, "hoja")) return DOMINIO_TIERRA;
    if (tiene(p, "luz") || tiene(p, "sol") || tiene(p, "brill") || tiene(p, "clar") || tiene(p, "dia") || tiene(p, "día") || tiene(p, "dorado") || tiene(p, "estrella") || tiene(p, "luna")) return DOMINIO_LUZ;
    if (tiene(p, "sombra") || tiene(p, "noche") || tiene(p, "oscur") || tiene(p, "negro") || tiene(p, "tiniebla") || tiene(p, "luto")) return DOMINIO_SOMBRA;
    if (tiene(p, "man") || tiene(p, "ojo") || tiene(p, "corazon") || tiene(p, "corazón") || tiene(p, "sangre") || tiene(p, "piel") || tiene(p, "boca") || tiene(p, "voz") || tiene(p, "cuerpo")) return DOMINIO_CUERPO;
    if (tiene(p, "amor") || tiene(p, "miedo") || tiene(p, "dolor") || tiene(p, "alegr") || tiene(p, "triste") || tiene(p, "odio") || tiene(p, "pena") || tiene(p, "deseo") || tiene(p, "soledad") || tiene(p, "esper")) return DOMINIO_EMOCION;
    if (tiene(p, "corre") || tiene(p, "cae") || tiene(p, "cayo") || tiene(p, "cayó") || tiene(p, "salta") || tiene(p, "huye") || tiene(p, "llega") || tiene(p, "camina") || tiene(p, "danza") || tiene(p, "gira") || tiene(p, "sube") || tiene(p, "baja")) return DOMINIO_MOVIMIENTO;
    if (tiene(p, "tiempo") || tiene(p, "hora") || tiene(p, "ayer") || tiene(p, "mañana") || tiene(p, "siempre") || tiene(p, "nunca") || tiene(p, "tarde") || tiene(p, "pronto") || tiene(p, "siglo")) return DOMINIO_TIEMPO;
    if (tiene(p, "son") || tiene(p, "canta") || tiene(p, "grita") || tiene(p, "ruido") || tiene(p, "silencio") || tiene(p, "musica") || tiene(p, "música") || tiene(p, "tambor")) return DOMINIO_SONIDO;
    if (tiene(p, "circul") || tiene(p, "esfera") || tiene(p, "cuadro") || tiene(p, "forma") || tiene(p, "linea") || tiene(p, "línea") || tiene(p, "punto")) return DOMINIO_FORMA;
    if (tiene(p, "vida") || tiene(p, "nace") || tiene(p, "vive") || tiene(p, "crece") || tiene(p, "niñ") || tiene(p, "semilla")) return DOMINIO_VIDA;
    if (tiene(p, "muerte") || tiene(p, "muere") || tiene(p, "murio") || tiene(p, "murió") || tiene(p, "tumba") || tiene(p, "fin")) return DOMINIO_MUERTE;
    return DOMINIO_NADA;
}

static Rasgo rasgo_de(const char *palabra) {
    Rasgo r;
    size_t n;
    size_t m;
    memset(&r, 0, sizeof(r));
    m = strlen(palabra);
    if (m >= sizeof(r.texto)) m = sizeof(r.texto) - 1;
    memcpy(r.texto, palabra, m);
    r.texto[m] = 0;
    n = strlen(r.texto);
    r.dominio = clasificar_dominio(r.texto);
    r.plural = (n > 1 && (r.texto[n - 1] == 's'));
    r.verbo = termina_con(r.texto, "ar") || termina_con(r.texto, "er") || termina_con(r.texto, "ir") || termina_con(r.texto, "ó") || termina_con(r.texto, "o") || termina_con(r.texto, "an") || termina_con(r.texto, "en") || termina_con(r.texto, "ando") || termina_con(r.texto, "iendo");
    r.adjetivo = termina_con(r.texto, "oso") || termina_con(r.texto, "osa") || termina_con(r.texto, "ado") || termina_con(r.texto, "ada") || termina_con(r.texto, "ble") || termina_con(r.texto, "nte");
    r.fuerza = (int)((n > 12 ? 12 : n) + (r.plural ? 2 : 0) + (r.verbo ? 3 : 0));
    return r;
}

static void pintar_rasgo(Rasgo r, int indice, int total) {
    uint32_t h = hash_texto(r.texto);
    int cx = (int)(h % 256);
    int cy = (int)((h / 256) % 256);
    int radio = 10 + r.fuerza * 3;
    int i;
    if (r.plural) radio += 10;
    if (r.dominio == DOMINIO_AGUA) {
        for (i = 0; i < 256; i++) {
            int y = 140 + (int)(sin((i + cx) * 0.08) * (8 + r.fuerza));
            poner(i, y, 40, 120, 220, 70);
            poner(i, y + 1, 40, 120, 220, 40);
        }
        circulo(cx, cy, radio, 30, 90, 200, 30);
    } else if (r.dominio == DOMINIO_FUEGO) {
        for (i = 0; i < radio; i++) circulo(cx + (int)(sin(i * 0.4) * i / 3), 220 - i * 3, radio - i / 2, 240, 90 + i, 20, 25);
    } else if (r.dominio == DOMINIO_AIRE) {
        for (i = 0; i < 8; i++) linea(0, cy + i * 10 - 40, 255, cy + i * 12 - 50 + (int)(h % 20), 180, 220, 255, 20);
    } else if (r.dominio == DOMINIO_TIERRA) {
        circulo(cx, 210, radio + 20, 70, 120, 50, 35);
        for (i = 0; i < radio; i++) linea(cx, 210, cx - radio + i * 2, 210 - radio - (int)(h % 30), 60, 160, 60, 30);
    } else if (r.dominio == DOMINIO_LUZ) {
        circulo(cx, cy, radio + 15, 255, 240, 150, 20);
        circulo(cx, cy, radio, 255, 230, 120, 45);
        circulo(cx, cy, radio / 2, 255, 255, 220, 70);
    } else if (r.dominio == DOMINIO_SOMBRA || r.dominio == DOMINIO_MUERTE) {
        for (i = 0; i < 256; i++) poner(i, 255 - i / 2, 0, 0, 0, 10);
        circulo(cx, cy, radio + 10, 20, 10, 30, 40);
    } else if (r.dominio == DOMINIO_EMOCION) {
        circulo(cx, cy, radio, 220, 70, 120, 35);
        circulo(255 - cx, 255 - cy, radio / 2, 180, 40, 90, 25);
    } else if (r.dominio == DOMINIO_MOVIMIENTO) {
        for (i = 0; i < 12; i++) linea(cx - 60 + i * 10, cy + i * 6, cx + 60 - i * 5, cy - i * 6, 255, 200, 60, 25);
    } else if (r.dominio == DOMINIO_CUERPO) {
        circulo(128, 110, 24 + r.fuerza, 210, 170, 140, 35);
        linea(128, 134, 128, 210, 210, 170, 140, 35);
    } else if (r.dominio == DOMINIO_SONIDO) {
        for (i = 0; i < 10; i++) circulo(cx, cy, radio + i * 8, 160, 200, 255, 8);
    } else if (r.dominio == DOMINIO_TIEMPO) {
        circulo(128, 128, 50 + r.fuerza, 200, 200, 200, 15);
        linea(128, 128, 128 + (indice * 7) % 40, 100, 240, 240, 240, 40);
    } else if (r.dominio == DOMINIO_FORMA) {
        for (i = -radio; i <= radio; i++) { poner(cx + i, cy - radio, 220, 220, 220, 35); poner(cx + i, cy + radio, 220, 220, 220, 35); poner(cx - radio, cy + i, 220, 220, 220, 35); poner(cx + radio, cy + i, 220, 220, 220, 35); }
    } else if (r.dominio == DOMINIO_VIDA) {
        circulo(cx, cy, radio, 80, 200, 90, 30);
        for (i = 0; i < 6; i++) circulo(cx + (int)(cos(i * 1.047) * radio), cy + (int)(sin(i * 1.047) * radio), radio / 2, 120, 220, 100, 20);
    } else {
        circulo(cx, cy, radio / 2 + 6, 120 + (int)(h % 100), 120 + (int)((h / 7) % 100), 140 + (int)((h / 13) % 100), 20);
    }
    if (r.verbo) {
        for (i = 0; i < 40; i++) poner((cx + i * 3) % 256, (cy + 120 + i) % 256, 255, 255, 255, 10);
    }
    (void)total;
}

static void escribir_ppm(const char *ruta) {
    FILE *f = fopen(ruta, "wb");
    int y, x;
    if (!f) return;
    fprintf(f, "P6\n256 256\n255\n");
    for (y = 0; y < 256; y++) {
        for (x = 0; x < 256; x++) {
            fputc(lienzo[y][x][0], f);
            fputc(lienzo[y][x][1], f);
            fputc(lienzo[y][x][2], f);
        }
    }
    fclose(f);
}

int obra_generar_desde_texto(const char *texto, const char *salida) {
    const char *p = texto;
    int total = 0;
    int indice = 0;
    Rasgo rasgos[1024];
    limpiar();
    while (*p) {
        while (*p && !(((*p) >= 'A' && (*p) <= 'Z') || ((*p) >= 'a' && (*p) <= 'z') || ((unsigned char)*p) >= 128)) p++;
        if (!*p) break;
        {
            const char *ini = p;
            char palabra[128];
            while (*p && (((*p) >= 'A' && (*p) <= 'Z') || ((*p) >= 'a' && (*p) <= 'z') || ((unsigned char)*p) >= 128)) p++;
            copiar_palabra(ini, (size_t)(p - ini), palabra);
            if (palabra[0] && total < 1024) rasgos[total++] = rasgo_de(palabra);
        }
    }
    for (indice = 0; indice < total; indice++) pintar_rasgo(rasgos[indice], indice, total);
    escribir_ppm(salida);
    return total;
}
