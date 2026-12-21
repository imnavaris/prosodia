#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

int obra_generar_desde_texto(const char *texto, const char *salida);

static size_t leer_propio(uint8_t **datos) {
    FILE *f = fopen("/proc/self/exe", "rb");
    long n;
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0) { fclose(f); return 0; }
    *datos = malloc((size_t)n);
    if (!*datos) { fclose(f); return 0; }
    if (fread(*datos, 1, (size_t)n, f) != (size_t)n) { free(*datos); *datos = NULL; fclose(f); return 0; }
    fclose(f);
    return (size_t)n;
}

int main(int argc, char **argv) {
    uint8_t *datos = NULL;
    size_t n = leer_propio(&datos);
    const char *marca = "PROSODIA_OBRA\n";
    size_t lm = strlen(marca);
    size_t i;
    const char *salida = "obra.ppm";
    if (argc > 2 && strcmp(argv[1], "-o") == 0) salida = argv[2];
    if (!datos || n < lm) { free(datos); return 1; }
    for (i = n - lm; ; i--) {
        if (memcmp(datos + i, marca, lm) == 0) {
            size_t inicio = i + lm;
            size_t largo = n - inicio;
            char *texto = malloc(largo + 1);
            int r;
            if (!texto) { free(datos); return 1; }
            memcpy(texto, datos + inicio, largo);
            texto[largo] = 0;
            r = obra_generar_desde_texto(texto, salida);
            fprintf(stderr, "prosodia: %d palabras -> %s\n", r, salida);
            free(texto);
            free(datos);
            return 0;
        }
        if (i == 0) break;
    }
    free(datos);
    return 1;
}