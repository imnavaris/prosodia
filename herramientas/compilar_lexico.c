#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char pleg[64];
    char lema[64];
    unsigned char cat;
} Registro;

static uint64_t fnv64(const unsigned char *datos, size_t largo) {
    uint64_t h = 1469598103934665603ULL;
    for (size_t i = 0; i < largo; i++) { h ^= datos[i]; h *= 1099511628211ULL; }
    return h;
}

static int decodificar(const unsigned char *s, size_t n, size_t *pos, uint32_t *cp) {
    if (*pos >= n) return 0;
    unsigned char a = s[*pos];
    if (a < 0x80) { *cp = a; (*pos)++; return 1; }
    unsigned val; int extra;
    if ((a & 0xe0) == 0xc0) { val = a & 0x1f; extra = 1; }
    else if ((a & 0xf0) == 0xe0) { val = a & 0x0f; extra = 2; }
    else if ((a & 0xf8) == 0xf0) { val = a & 0x07; extra = 3; }
    else return -1;
    if (*pos + (size_t)extra >= n) return -1;
    for (int i = 1; i <= extra; i++) {
        unsigned char b = s[*pos + (size_t)i];
        if ((b & 0xc0) != 0x80) return -1;
        val = (val << 6) | (b & 0x3f);
    }
    *cp = val;
    *pos += (size_t)extra + 1;
    return 1;
}

static uint32_t minuscula(uint32_t cp) {
    if (cp >= 'A' && cp <= 'Z') return cp + 32;
    if (cp == 0xc1) return 0xe1;
    if (cp == 0xc9) return 0xe9;
    if (cp == 0xcd) return 0xed;
    if (cp == 0xd3) return 0xf3;
    if (cp == 0xda) return 0xfa;
    if (cp == 0xdc) return 0xfc;
    if (cp == 0xd1) return 0xf1;
    if (cp >= 0xc0 && cp <= 0xde && cp != 0xd7) return cp + 32;
    return cp;
}

static char plegar(uint32_t cp) {
    cp = minuscula(cp);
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

static void plegar_utf8(const char *entrada, char *salida, size_t cap) {
    size_t n = strlen(entrada), i = 0, o = 0;
    while (i < n) {
        uint32_t cp;
        if (decodificar((const unsigned char *)entrada, n, &i, &cp) <= 0) break;
        char c = plegar(cp);
        if (c != ' ' && o + 1 < cap) salida[o++] = c;
    }
    salida[o] = 0;
}

static void minusculas(const char *entrada, char *salida, size_t cap) {
    size_t n = strlen(entrada), i = 0, o = 0;
    while (i < n) {
        uint32_t cp;
        if (decodificar((const unsigned char *)entrada, n, &i, &cp) <= 0) break;
        cp = minuscula(cp);
        if (cp < 0x80) {
            if (o + 1 < cap) salida[o++] = (char)cp;
        } else if (cp < 0x800) {
            if (o + 2 < cap) { salida[o++] = (char)(0xc0 | (cp >> 6)); salida[o++] = (char)(0x80 | (cp & 0x3f)); }
        } else {
            if (o + 3 < cap) { salida[o++] = (char)(0xe0 | (cp >> 12)); salida[o++] = (char)(0x80 | ((cp >> 6) & 0x3f)); salida[o++] = (char)(0x80 | (cp & 0x3f)); }
        }
    }
    salida[o] = 0;
}

static int insertar(Registro *regs, uint32_t *tabla, size_t cap, size_t *n,
                    const char *lema_entrada, const char *forma_entrada, unsigned char cat) {
    char lema[64], forma[64], pleg[64];
    minusculas(lema_entrada, lema, sizeof lema);
    minusculas(forma_entrada, forma, sizeof forma);
    plegar_utf8(forma, pleg, sizeof pleg);
    if (!pleg[0]) return 0;
    uint64_t h = fnv64((const unsigned char *)pleg, strlen(pleg));
    size_t slot = (size_t)(h & (cap - 1));
    while (tabla[slot]) {
        size_t idx = tabla[slot] - 1;
        if (strcmp(regs[idx].pleg, pleg) == 0) {
            unsigned char previa = regs[idx].cat;
            if ((cat == 1 && previa != 1) || (cat == 0 && previa == 2)) {
                regs[idx].cat = cat;
                snprintf(regs[idx].lema, sizeof regs[idx].lema, "%s", lema);
            }
            return 0;
        }
        slot = (slot + 1) & (cap - 1);
    }
    if (*n >= cap) return -1;
    size_t idx = (*n)++;
    snprintf(regs[idx].pleg, sizeof regs[idx].pleg, "%s", pleg);
    snprintf(regs[idx].lema, sizeof regs[idx].lema, "%s", lema);
    regs[idx].cat = cat;
    tabla[slot] = (uint32_t)(idx + 1);
    return 0;
}

int main(int argc, char **argv) {
    const char *salida = argc > 1 ? argv[1] : "diccionarios/lexico.bin";
    const char *extras = argc > 2 ? argv[2] : NULL;
    size_t cap = 1u << 20, n = 0;
    Registro *regs = calloc(cap, sizeof(Registro));
    uint32_t *tabla = calloc(cap, sizeof(uint32_t));
    if (!regs || !tabla) return 1;
    char linea[4096];
    while (fgets(linea, sizeof linea, stdin)) {
        if (linea[0] == '#' || linea[0] == '\n') continue;
        char *campos[6] = {0};
        int k = 0;
        char *p = linea;
        while (k < 6) {
            campos[k++] = p;
            char *t = strchr(p, '\t');
            if (!t) break;
            *t = 0;
            p = t + 1;
        }
        if (k < 3) continue;
        char *fin = strchr(campos[2], '\n');
        if (fin) *fin = 0;
        unsigned char cat = 0;
        if (strcmp(campos[1], "verb") == 0) cat = 1;
        else if (strcmp(campos[1], "noun") == 0) cat = 0;
        else if (strcmp(campos[1], "adjective") == 0) cat = 2;
        if (insertar(regs, tabla, cap, &n, campos[0], campos[2], cat)) return 1;
        if (cat == 1 && k >= 4 && strstr(campos[3], "ptcp")) {
            size_t lf = strlen(campos[2]);
            if (lf >= 2 && lf < 60 && campos[2][lf - 1] == 'o') {
                char fem[64], plur[64], femp[64];
                memcpy(fem, campos[2], lf - 1);
                fem[lf - 1] = 'a';
                fem[lf] = 0;
                snprintf(plur, sizeof plur, "%ss", campos[2]);
                memcpy(femp, campos[2], lf - 1);
                femp[lf - 1] = 'a';
                femp[lf] = 's';
                femp[lf + 1] = 0;
                if (insertar(regs, tabla, cap, &n, campos[2], fem, 2)) return 1;
                if (insertar(regs, tabla, cap, &n, campos[2], plur, 2)) return 1;
                if (insertar(regs, tabla, cap, &n, campos[2], femp, 2)) return 1;
            }
        }
    }
    if (extras) {
        FILE *fe = fopen(extras, "r");
        if (!fe) return 1;
        char linea_extra[256];
        while (fgets(linea_extra, sizeof linea_extra, fe)) {
            char *tab = strchr(linea_extra, '\t');
            if (!tab) continue;
            *tab = 0;
            int cat = atoi(tab + 1);
            if (cat < 0 || cat > 4) continue;
            char *nl = strchr(linea_extra, '\n');
            if (nl) *nl = 0;
            char *nl2 = strchr(linea_extra, '\r');
            if (nl2) *nl2 = 0;
            if (insertar(regs, tabla, cap, &n, linea_extra, linea_extra, (unsigned char)cat)) return 1;
        }
        fclose(fe);
    }
    char temporal[1024];
    if (snprintf(temporal, sizeof temporal, "%s.tmp", salida) >= (int)sizeof temporal) return 1;
    FILE *f = fopen(temporal, "wb");
    if (!f) return 1;
    uint32_t total = (uint32_t)n;
    uint32_t tcap = 1;
    while (tcap < total * 2u + 1u) tcap <<= 1;
    uint32_t *t = malloc((size_t)tcap * sizeof(uint32_t));
    uint32_t *offsets = malloc((size_t)total * sizeof(uint32_t));
    if (!t || !offsets) { fclose(f); remove(temporal); return 1; }
    memset(t, 0xff, (size_t)tcap * sizeof(uint32_t));
    size_t pos = 0;
    for (uint32_t i = 0; i < total; i++) {
        offsets[i] = (uint32_t)pos;
        pos += 6 + strlen(regs[i].pleg) + strlen(regs[i].lema);
    }
    for (uint32_t i = 0; i < total; i++) {
        uint64_t h = fnv64((const unsigned char *)regs[i].pleg, strlen(regs[i].pleg));
        uint32_t slot = (uint32_t)(h & (tcap - 1u));
        while (t[slot] != 0xffffffffu) slot = (slot + 1u) & (tcap - 1u);
        t[slot] = offsets[i];
    }
    int escritura_ok = 1;
    if (fwrite("LEX2", 1, 4, f) != 4) escritura_ok = 0;
    if (escritura_ok && fwrite(&total, 4, 1, f) != 1) escritura_ok = 0;
    if (escritura_ok && fwrite(&tcap, 4, 1, f) != 1) escritura_ok = 0;
    if (escritura_ok && fwrite(t, 4, tcap, f) != tcap) escritura_ok = 0;
    for (size_t i = 0; escritura_ok && i < n; i++) {
        uint16_t lp = (uint16_t)strlen(regs[i].pleg);
        uint16_t ll = (uint16_t)strlen(regs[i].lema);
        unsigned char cat = regs[i].cat;
        if (fwrite(&lp, 2, 1, f) != 1 || fwrite(&ll, 2, 1, f) != 1 ||
            fwrite(&cat, 1, 1, f) != 1 || fputc(0, f) == EOF ||
            fwrite(regs[i].pleg, 1, lp, f) != lp || fwrite(regs[i].lema, 1, ll, f) != ll) {
            escritura_ok = 0;
        }
    }
    int cierre_fallo = fclose(f) != 0;
    if (!escritura_ok || cierre_fallo) {
        remove(temporal);
        free(offsets);
        free(t);
        free(tabla);
        free(regs);
        return 1;
    }
    if (rename(temporal, salida) != 0) {
        remove(temporal);
        free(offsets);
        free(t);
        free(tabla);
        free(regs);
        return 1;
    }
    free(offsets);
    free(t);
    fprintf(stderr, "Lexico: %u formas -> %s\n", total, salida);
    free(tabla);
    free(regs);
    return 0;
}
