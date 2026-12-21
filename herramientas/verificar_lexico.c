#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char forma[256];
    char operacion[128];
    char parametro[128];
} Fila;

static int comparar_fila(const void *a, const void *b) {
    const Fila *x = a;
    const Fila *y = b;
    return strcmp(x->forma, y->forma);
}

static int comparar_desc(const void *a, const void *b) {
    const Fila *x = a;
    const Fila *y = b;
    int c = strcmp(x->operacion, y->operacion);
    if (c != 0) return c;
    return strcmp(x->parametro, y->parametro);
}

static int verificar(const char *ruta) {
    FILE *f = fopen(ruta, "r");
    if (!f) {
        printf("LEX_ERR archivo_no_legible %s\n", ruta);
        return 0;
    }
    Fila *filas = NULL;
    size_t n = 0, cap = 0;
    char linea[1024];
    int ok = 1;
    while (fgets(linea, sizeof(linea), f)) {
        char *nl = strchr(linea, '\n');
        if (nl) *nl = 0;
        if (linea[0] == 0) continue;
        char *campos[5];
        int nc = 0;
        char *p = linea;
        while (nc < 5) {
            campos[nc++] = p;
            char *t = strchr(p, '\t');
            if (!t) break;
            *t = 0;
            p = t + 1;
        }
        if (nc != 5) {
            printf("LEX_ERR campos_invalidos %s\n", ruta);
            ok = 0;
            break;
        }
        if (n == cap) { cap = cap ? cap * 2 : 256; filas = realloc(filas, cap * sizeof(Fila)); }
        memset(&filas[n], 0, sizeof(Fila));
        strncpy(filas[n].forma, campos[0], sizeof(filas[n].forma) - 1);
        strncpy(filas[n].operacion, campos[2], sizeof(filas[n].operacion) - 1);
        strncpy(filas[n].parametro, campos[3], sizeof(filas[n].parametro) - 1);
        n++;
    }
    fclose(f);
    if (ok) {
        qsort(filas, n, sizeof(Fila), comparar_fila);
        for (size_t i = 1; i < n; i++) {
            if (strcmp(filas[i].forma, filas[i - 1].forma) == 0) {
                printf("LEX_ERR forma_repetida %s\n", filas[i].forma);
                ok = 0;
                break;
            }
        }
    }
    if (ok) {
        qsort(filas, n, sizeof(Fila), comparar_desc);
        for (size_t i = 1; i < n; i++) {
            if (strcmp(filas[i].operacion, filas[i - 1].operacion) == 0 &&
                strcmp(filas[i].parametro, filas[i - 1].parametro) == 0) {
                printf("LEX_ERR descriptor_repetido %s\n", filas[i].forma);
                ok = 0;
                break;
            }
        }
    }
    char *base = strrchr(ruta, '/');
    base = base ? base + 1 : (char *)ruta;
    if (ok && strcmp(base, "base.tsv") == 0 && n != 2000) {
        printf("LEX_ERR base_no_tiene_2000 %zu\n", n);
        ok = 0;
    }
    free(filas);
    return ok;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        printf("LEX_ERR sin_archivos\n");
        return 1;
    }
    for (int i = 1; i < argc; i++) {
        if (!verificar(argv[i])) return 1;
    }
    return 0;
}
