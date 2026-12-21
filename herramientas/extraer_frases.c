#include <ctype.h>
#include <stdio.h>
#include <string.h>

static void extraer_valor(const char *linea, const char *clave, char *destino, size_t cap) {
    const char *p = strstr(linea, clave);
    if (!p) return;
    p += strlen(clave);
    while (*p && *p != '"') p++;
    if (*p != '"') return;
    p++;
    size_t o = 0;
    while (*p && *p != '"' && o + 1 < cap) {
        if (*p == '\\') { p++; if (*p) p++; continue; }
        destino[o++] = *p++;
    }
    destino[o] = 0;
}

int main(void) {
    char linea[4096];
    char texto[128] = "";
    char pos[32] = "";
    int tiene_texto = 0;
    while (fgets(linea, sizeof linea, stdin)) {
        if (strstr(linea, "\"spanishText\"")) {
            texto[0] = 0;
            pos[0] = 0;
            extraer_valor(linea, "\"spanishText\"", texto, sizeof texto);
            tiene_texto = texto[0] != 0;
        } else if (strstr(linea, "\"partOfSpeech\"")) {
            extraer_valor(linea, "\"partOfSpeech\"", pos, sizeof pos);
            if (tiene_texto && pos[0]) {
                int cat = 0;
                if (strcmp(pos, "adverb") == 0) cat = 3;
                else if (strcmp(pos, "preposition") == 0 || strcmp(pos, "conjunction") == 0 ||
                         strcmp(pos, "determiner") == 0 || strcmp(pos, "pronoun") == 0 ||
                         strcmp(pos, "interjection") == 0 || strcmp(pos, "numeral") == 0) cat = 4;
                if (cat && !strchr(texto, ' ')) printf("%s\t%d\n", texto, cat);
            }
            tiene_texto = 0;
        }
    }
    return 0;
}
