#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/stat.h>

typedef unsigned char u8;

extern const u8 corredor_inicio[];
extern const u8 corredor_fin[];

int obra_generar_desde_texto(const char *texto, const char *salida);

static u8 *leer_archivo(const char *ruta, size_t *largo) {
    FILE *f = fopen(ruta, "rb");
    long n;
    u8 *buf;
    size_t leido;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return NULL; }
    buf = malloc((size_t)n + 1);
    if (!buf) { fclose(f); return NULL; }
    leido = fread(buf, 1, (size_t)n, f);
    fclose(f);
    buf[leido] = 0;
    *largo = leido;
    return buf;
}

static int ejecutar_programa(const char *entrada, const char *salida) {
    size_t largo = 0;
    u8 *texto = leer_archivo(entrada, &largo);
    int n;
    if (!texto) {
        fprintf(stderr, "No se pudo leer %s\n", entrada);
        return 1;
    }
    n = obra_generar_desde_texto((const char *)texto, salida);
    free(texto);
    fprintf(stderr, "prosodia: %d palabras -> %s\n", n, salida);
    return 0;
}

static int compilar_a_archivo(const char *entrada, const char *salida) {
    size_t largo;
    u8 *texto = leer_archivo(entrada, &largo);
    size_t tam_corredor;
    size_t marca_largo;
    const char *marca = "PROSODIA_OBRA\n";
    FILE *f;
    if (!texto) {
        fprintf(stderr, "No se pudo leer %s\n", entrada);
        return 1;
    }
    tam_corredor = (size_t)(corredor_fin - corredor_inicio);
    marca_largo = strlen(marca);
    f = fopen(salida, "wb");
    if (!f) {
        fprintf(stderr, "No se pudo escribir %s\n", salida);
        free(texto);
        return 1;
    }
    fwrite(corredor_inicio, 1, tam_corredor, f);
    fwrite(marca, 1, marca_largo, f);
    fwrite(texto, 1, largo, f);
    fclose(f);
    chmod(salida, 0755);
    free(texto);
    return 0;
}

static void analizar_poema(const char *entrada) {
    size_t largo = 0;
    u8 *texto = leer_archivo(entrada, &largo);
    size_t i = 0;
    size_t palabras = 0;
    if (!texto) {
        fprintf(stderr, "No se pudo leer %s\n", entrada);
        return;
    }
    while (i < largo) {
        while (i < largo && !((texto[i] >= 'A' && texto[i] <= 'Z') || (texto[i] >= 'a' && texto[i] <= 'z') || texto[i] >= 128)) i++;
        if (i >= largo) break;
        while (i < largo && ((texto[i] >= 'A' && texto[i] <= 'Z') || (texto[i] >= 'a' && texto[i] <= 'z') || texto[i] >= 128)) i++;
        palabras++;
    }
    printf("POEMA %zu palabras\n", palabras);
    free(texto);
}

int main(int argc, char **argv) {
    const char *entrada = NULL;
    const char *salida = "obra.ppm";
    int i;
    if (argc < 2) {
        fprintf(stderr, "Uso: prosodia <ejecutar|compilar|analizar|version> poema.prs [-o salida]\n");
        return 1;
    }
    if (strcmp(argv[1], "version") == 0) {
        printf("Prosodia 0.1\n");
        return 0;
    }
    for (i = 2; i < argc; i++) {
        if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) salida = argv[++i];
        else if (!entrada) entrada = argv[i];
    }
    if (strcmp(argv[1], "ejecutar") == 0) {
        if (!entrada) { fprintf(stderr, "Falta entrada\n"); return 1; }
        return ejecutar_programa(entrada, salida);
    }
    if (strcmp(argv[1], "compilar") == 0) {
        if (!entrada) { fprintf(stderr, "Falta entrada\n"); return 1; }
        if (argc < 4) salida = "obra";
        return compilar_a_archivo(entrada, salida);
    }
    if (strcmp(argv[1], "analizar") == 0) {
        if (!entrada) { fprintf(stderr, "Falta entrada\n"); return 1; }
        analizar_poema(entrada);
        return 0;
    }
    fprintf(stderr, "Orden desconocida: %s\n", argv[1]);
    return 1;
}
