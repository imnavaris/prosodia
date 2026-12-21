#include "mundo.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    PAL_VACIA = 0, PAL_SUST, PAL_VERBO, PAL_ADJ, PAL_ADV, PAL_NUM, PAL_COPULA, PAL_NEG, PAL_DESCONOCIDA
};

typedef struct {
    char texto[80];
    char pleg[80];
    int tipo;
    int accion;
    int clausula;
    double numero;
} Palabra;

typedef struct {
    Palabra *datos;
    int cantidad;
    int capacidad;
    int versos;
    int estrofas;
    int clausulas;
} Texto;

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

static int letra_cp(uint32_t cp) {
    if (cp >= 'A' && cp <= 'Z') return 1;
    if (cp >= 'a' && cp <= 'z') return 1;
    if (cp >= 0xc0 && cp <= 0x24f && cp != 0xd7 && cp != 0xf7) return 1;
    return 0;
}

static uint32_t minuscula_cp(uint32_t cp) {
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

static char plegar_cp(uint32_t cp) {
    cp = minuscula_cp(cp);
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

static void escribir_cp(char *destino, size_t cap, size_t *o, uint32_t cp) {
    if (cp < 0x80) { if (*o + 1 < cap) destino[(*o)++] = (char)cp; }
    else if (cp < 0x800) {
        if (*o + 2 < cap) {
            destino[(*o)++] = (char)(0xc0 | (cp >> 6));
            destino[(*o)++] = (char)(0x80 | (cp & 0x3f));
        }
    } else {
        if (*o + 3 < cap) {
            destino[(*o)++] = (char)(0xe0 | (cp >> 12));
            destino[(*o)++] = (char)(0x80 | ((cp >> 6) & 0x3f));
            destino[(*o)++] = (char)(0x80 | (cp & 0x3f));
        }
    }
}

static void construir_palabra(const unsigned char *s, size_t n, char *texto, size_t capt, char *pleg, size_t capp) {
    size_t i = 0, ot = 0, op = 0;
    while (i < n) {
        uint32_t cp;
        if (decodificar(s, n, &i, &cp) <= 0) break;
        cp = minuscula_cp(cp);
        escribir_cp(texto, capt, &ot, cp);
        char c = plegar_cp(cp);
        if (op + 1 < capp && c != ' ') pleg[op++] = c;
    }
    texto[ot] = 0;
    pleg[op] = 0;
}

static int es_vacia(const char *p) {
    static const char *vacias[] = {
        "el", "la", "los", "las", "un", "una", "unos", "unas", "lo", "al", "del",
        "de", "a", "en", "y", "e", "o", "u", "que", "se", "su", "sus", "mi", "mis",
        "tu", "tus", "nuestro", "nuestra", "nuestros", "nuestras", "este", "esta",
        "estos", "estas", "ese", "esa", "esos", "esas", "aquel", "aquella",
        "con", "por", "para", "sin", "sobre", "bajo", "entre", "hacia", "hasta",
        "desde", "durante", "contra", "segun", "ni", "pero", "mas", "muy", "tan",
        "como", "cuando", "donde", "quien", "cual", "cuyo", "cuya", "todo", "toda",
        "todos", "todas", "otro", "otra", "otros", "otras", "cada", "algo", "alguien",
        "nada", "nadie", "mismo", "misma", "tambien", "solo", "ya", "aun", "asi",
        "entonces", "luego", "despues", "antes", "ahora", "aqui", "ahi", "alli",
        "ello", "ellos", "ellas", "nosotros", "vosotros", "yo", "ella",
        "le", "les", "me", "te", "nos", "os", "mucho", "mucha", "muchos", "muchas",
        "poco", "poca", "tanto", "tanta", "cuan", "sea", "sino", "aunque",
        "porque", "pues", "mientras", "jamás", "jamas", "nunca", "no", "si",
        "aquello", "eso", "esto", "aquellos", "aquellas", "cualquiera", "quienquiera",
        "consigo", "usted", "ustedes", "vos", "nosotras", "vosotras", "ambos", "ambas",
        "demas", "quizas", "quiza", "acaso", "apenas", "casi", "salvo", "excepto",
        "mediante", "despacio", "lejos", "cerca", "dentro", "fuera", "arriba", "abajo",
        "adentro", "afuera", "encima", "debajo", "delante", "detras", "alrededor", NULL
    };
    for (int i = 0; vacias[i]; i++) if (strcmp(p, vacias[i]) == 0) return 1;
    return 0;
}

static int es_negacion(const char *p) {
    return strcmp(p, "no") == 0 || strcmp(p, "nunca") == 0 || strcmp(p, "jamas") == 0 ||
           strcmp(p, "sin") == 0 || strcmp(p, "ni") == 0 || strcmp(p, "nadie") == 0 ||
           strcmp(p, "nada") == 0;
}

static int valor_numero(const char *p, double *valor) {
    static const struct { const char *n; double v; } nums[] = {
        { "cero", 0 }, { "uno", 1 }, { "una", 1 }, { "dos", 2 }, { "tres", 3 },
        { "cuatro", 4 }, { "cinco", 5 }, { "seis", 6 }, { "siete", 7 }, { "ocho", 8 },
        { "nueve", 9 }, { "diez", 10 }, { "once", 11 }, { "doce", 12 }, { "trece", 13 },
        { "catorce", 14 }, { "quince", 15 }, { "dieciseis", 16 }, { "diecisiete", 17 },
        { "dieciocho", 18 }, { "diecinueve", 19 }, { "veinte", 20 }, { "treinta", 30 },
        { "cuarenta", 40 }, { "cincuenta", 50 }, { "sesenta", 60 }, { "setenta", 70 },
        { "ochenta", 80 }, { "noventa", 90 }, { "cien", 100 }, { "ciento", 100 },
        { "doscientos", 200 }, { "trescientos", 300 }, { "cuatrocientos", 400 },
        { "quinientos", 500 }, { "seiscientos", 600 }, { "setecientos", 700 },
        { "ochocientos", 800 }, { "novecientos", 900 }, { "mil", 1000 },
        { "millon", 1000000 }, { "millones", 1000000 }
    };
    for (size_t i = 0; i < sizeof nums / sizeof nums[0]; i++) {
        if (strcmp(p, nums[i].n) == 0) { *valor = nums[i].v; return 1; }
    }
    return 0;
}

typedef struct { const char *n; double r, g, b; } ColorNombre;

static int color_de(const char *p, double *r, double *g, double *b) {
    static const ColorNombre colores[] = {
        { "azul", 45, 95, 225 }, { "celeste", 105, 185, 240 }, { "rojo", 225, 55, 55 },
        { "roja", 225, 55, 55 }, { "verde", 55, 180, 85 }, { "amarillo", 240, 220, 65 },
        { "blanco", 240, 240, 235 }, { "blanca", 240, 240, 235 }, { "negro", 18, 18, 26 },
        { "negra", 18, 18, 26 }, { "violeta", 150, 75, 205 }, { "purpura", 130, 50, 165 },
        { "rosa", 235, 120, 175 }, { "naranja", 245, 140, 45 }, { "gris", 135, 138, 150 },
        { "dorado", 235, 190, 75 }, { "plateado", 205, 215, 225 }, { "marron", 125, 82, 52 },
        { "turquesa", 45, 190, 190 }, { "carmesi", 190, 30, 60 }, { "indigo", 70, 55, 160 },
        { "ocaso", 230, 95, 70 }, { "marfil", 235, 225, 200 }, { "cobre", 190, 110, 60 },
        { NULL, 0, 0, 0 }
    };
    for (int i = 0; colores[i].n; i++) {
        if (strcmp(p, colores[i].n) == 0) { *r = colores[i].r; *g = colores[i].g; *b = colores[i].b; return 1; }
    }
    return 0;
}

static int es_adjetivo(const char *p) {
    static const char *adjs[] = {
        "infinito", "infinita", "eterno", "eterna", "inmenso", "inmensa", "enorme",
        "grande", "grandes", "pequeno", "pequena", "alto", "alta", "bajo", "baja",
        "profundo", "profunda", "largo", "larga", "corto", "corta", "oscuro", "oscura",
        "claro", "clara", "brillante", "brillantes", "luminoso", "luminosa", "suave",
        "dulce", "amargo", "amarga", "frio", "fria", "caliente", "tibio", "viejo",
        "vieja", "nuevo", "nueva", "roto", "rota", "vivo", "viva", "muerto", "muerta",
        "triste", "alegre", "solo", "sola", "unico", "unica", "primero", "primera",
        "ultimo", "ultima", "tenue", "denso", "densa", "transparente", "opaco",
        "opaca", "intenso", "intensa", "lento", "lenta", "rapido", "rapida", "veloz",
        "antiguo", "antigua", "sagrado", "sagrada", "secreto", "secreta", "desnudo",
        "desnuda", "abierto", "abierta", "cerrado", "cerrada", "quebrado", "quebrada",
        "fino", "fina", "dormido", "dormida", "minimo", "minima", "aislado", "aislada",
        "estatico", "estatica", "inmovil", "quieto", "quieta", "caotico", "caotica", "salvaje",
        "armonico", "armonica", "sereno", "serena", "ordenado", "ordenada", "lento", "lenta",
        "rapido", "rapida", "veloz", "presto", "vivo", "viva", "dinamico", "dinamica", "vibrante",
        "intenso", "intensa", "tenue", "tenues", "opaco", "opaca", "transparente", "sutil",
        "denso", "densa", "densos", "densas", "frio", "fria", "frios", "frias", "calido", "calida",
        "calidos", "calidas", "apagado", "apagada", "diminuto", "diminuta", "minusculo", "minuscula",
        "acelerado", "acelerada", "oscuro", "oscura", "claro", "clara", "antiguo", "antigua",
        NULL
    };
    for (int i = 0; adjs[i]; i++) if (strcmp(p, adjs[i]) == 0) return 1;
    size_t l = strlen(p);
    if (l > 4) {
        const char *suf = p + l - 4;
        if (strcmp(suf, "osos") == 0 || strcmp(suf, "osas") == 0) return 1;
    }
    if (l > 3) {
        const char *suf = p + l - 3;
        if (strcmp(suf, "oso") == 0 || strcmp(suf, "osa") == 0 || strcmp(suf, "ble") == 0) return 1;
    }
    double r, g, b;
    if (color_de(p, &r, &g, &b)) return 1;
    return 0;
}

typedef struct { int accion; const char *raiz; } RaizVerbal;

static const RaizVerbal raices_verbales[] = {
    { ACC_SER, "es" }, { ACC_SER, "son" }, { ACC_SER, "era" }, { ACC_SER, "eran" },
    { ACC_SER, "fue" }, { ACC_SER, "fueron" }, { ACC_SER, "ser" }, { ACC_SER, "estar" },
    { ACC_SER, "esta" }, { ACC_SER, "estan" }, { ACC_SER, "estaba" }, { ACC_SER, "estaban" },
    { ACC_SER, "estuvo" }, { ACC_SER, "estuvieron" }, { ACC_SER, "parece" }, { ACC_SER, "parecia" },
    { ACC_SER, "sido" }, { ACC_SER, "siendo" }, { ACC_SER, "hay" }, { ACC_SER, "habia" },
    { ACC_DESVANECER, "desvanec" }, { ACC_DESVANECER, "pudr" }, { ACC_DESVANECER, "muer" },
    { ACC_DESVANECER, "mur" }, { ACC_DESVANECER, "morir" }, { ACC_DESVANECER, "desaparec" },
    { ACC_DESVANECER, "disolv" }, { ACC_DESVANECER, "derrit" }, { ACC_DESVANECER, "romp" },
    { ACC_DESVANECER, "quebr" }, { ACC_DESVANECER, "borr" }, { ACC_DESVANECER, "apag" },
    { ACC_DESVANECER, "sec" }, { ACC_DESVANECER, "quem" }, { ACC_DESVANECER, "consum" },
    { ACC_DESVANECER, "gast" }, { ACC_DESVANECER, "erosion" }, { ACC_DESVANECER, "hund" },
    { ACC_DESVANECER, "acab" }, { ACC_DESVANECER, "termin" }, { ACC_DESVANECER, "caer" },
    { ACC_DESVANECER, "cae" }, { ACC_DESVANECER, "cayo" }, { ACC_DESVANECER, "cayeron" },
    { ACC_DESVANECER, "cayendo" }, { ACC_DESVANECER, "caia" }, { ACC_DESVANECER, "cadu" },
    { ACC_NACER, "nac" }, { ACC_NACER, "crec" }, { ACC_NACER, "surg" }, { ACC_NACER, "brot" },
    { ACC_NACER, "florec" }, { ACC_NACER, "germin" }, { ACC_NACER, "engendr" }, { ACC_NACER, "crear" },
    { ACC_NACER, "crea" }, { ACC_NACER, "constru" }, { ACC_NACER, "levant" }, { ACC_NACER, "alz" },
    { ACC_NACER, "encend" }, { ACC_NACER, "parir" }, { ACC_NACER, "pari" },
    { ACC_ONDULAR, "ondul" }, { ACC_ONDULAR, "tembl" }, { ACC_ONDULAR, "tiemb" }, { ACC_ONDULAR, "vibr" }, { ACC_ONDULAR, "oscil" },
    { ACC_ONDULAR, "respir" }, { ACC_ONDULAR, "lat" }, { ACC_ONDULAR, "puls" }, { ACC_ONDULAR, "mec" },
    { ACC_ONDULAR, "agit" }, { ACC_ONDULAR, "sopl" }, { ACC_ONDULAR, "inund" }, { ACC_ONDULAR, "cubr" },
    { ACC_ONDULAR, "llen" }, { ACC_ONDULAR, "bog" }, { ACC_ONDULAR, "flot" },
    { ACC_BRILLAR, "brill" }, { ACC_BRILLAR, "ilumin" }, { ACC_BRILLAR, "alumbr" },
    { ACC_BRILLAR, "respland" }, { ACC_BRILLAR, "ard" }, { ACC_BRILLAR, "flame" },
    { ACC_BRILLAR, "centell" }, { ACC_BRILLAR, "destell" }, { ACC_BRILLAR, "reluc" },
    { ACC_BRILLAR, "reflej" }, { ACC_BRILLAR, "proyect" },
    { ACC_SONAR, "cant" }, { ACC_SONAR, "suen" }, { ACC_SONAR, "sonar" }, { ACC_SONAR, "reson" },
    { ACC_SONAR, "grit" }, { ACC_SONAR, "susurr" }, { ACC_SONAR, "habl" }, { ACC_SONAR, "decir" },
    { ACC_SONAR, "dij" }, { ACC_SONAR, "llam" }, { ACC_SONAR, "tan" }, { ACC_SONAR, "silb" },
    { ACC_SONAR, "aull" }, { ACC_SONAR, "rez" }, { ACC_SONAR, "recit" }, { ACC_SONAR, "nombr" },
    { ACC_SONAR, "murmur" }, { ACC_SONAR, "musit" }, { ACC_MOVER, "toc" },
    { ACC_UNIR, "un" }, { ACC_UNIR, "junt" }, { ACC_UNIR, "at" }, { ACC_UNIR, "enlaz" },
    { ACC_UNIR, "tej" }, { ACC_UNIR, "trenz" }, { ACC_UNIR, "abraz" }, { ACC_UNIR, "atrae" }, { ACC_UNIR, "atraer" },
    { ACC_UNIR, "sostien" }, { ACC_UNIR, "sujet" }, { ACC_UNIR, "contien" }, { ACC_UNIR, "guard" },
    { ACC_UNIR, "recuerd" }, { ACC_UNIR, "record" }, { ACC_UNIR, "am" }, { ACC_UNIR, "quier" },
    { ACC_SEPARAR, "separ" }, { ACC_SEPARAR, "divid" }, { ACC_SEPARAR, "dispers" }, { ACC_SEPARAR, "empuj" },
    { ACC_SEPARAR, "rechaz" }, { ACC_SEPARAR, "abr" }, { ACC_SEPARAR, "solt" }, { ACC_SEPARAR, "liber" },
    { ACC_SEPARAR, "olvid" }, { ACC_SEPARAR, "perd" }, { ACC_SEPARAR, "dej" }, { ACC_SEPARAR, "abandon" },
    { ACC_TRANSFORMAR, "transform" }, { ACC_TRANSFORMAR, "cambi" }, { ACC_TRANSFORMAR, "convert" },
    { ACC_TRANSFORMAR, "volv" }, { ACC_TRANSFORMAR, "deform" }, { ACC_TRANSFORMAR, "torc" },
    { ACC_TRANSFORMAR, "molde" }, { ACC_TRANSFORMAR, "esculp" }, { ACC_TRANSFORMAR, "pint" },
    { ACC_TRANSFORMAR, "dibuj" }, { ACC_TRANSFORMAR, "escrib" },
    { ACC_PENSAR, "pens" }, { ACC_PENSAR, "imag" }, { ACC_PENSAR, "cre" }, { ACC_PENSAR, "sab" },
    { ACC_PENSAR, "entiend" }, { ACC_PENSAR, "comprend" }, { ACC_PENSAR, "mir" }, { ACC_PENSAR, "ve" },
    { ACC_PENSAR, "vio" }, { ACC_PENSAR, "ver" }, { ACC_PENSAR, "observ" }, { ACC_PENSAR, "contempl" },
    { ACC_PENSAR, "esper" }, { ACC_PENSAR, "dese" }, { ACC_PENSAR, "son" }, { ACC_PENSAR, "sonar" },
    { ACC_CAUSAR, "caus" }, { ACC_CAUSAR, "provoc" }, { ACC_CAUSAR, "origin" }, { ACC_CAUSAR, "culp" },
    { ACC_CAUSAR, "responsab" }, { ACC_CAUSAR, "deb" }, { ACC_CAUSAR, "motiv" },
    { ACC_MOVER, "mov" }, { ACC_MOVER, "muev" }, { ACC_MOVER, "iba" }, { ACC_MOVER, "van" }, { ACC_MOVER, "atrav" },
    { ACC_MOVER, "camin" }, { ACC_MOVER, "corr" }, { ACC_MOVER, "vol" }, { ACC_MOVER, "vuel" }, { ACC_MOVER, "nad" },
    { ACC_MOVER, "fluy" }, { ACC_MOVER, "fluir" }, { ACC_MOVER, "viaj" }, { ACC_MOVER, "cruz" },
    { ACC_MOVER, "sub" }, { ACC_MOVER, "baj" }, { ACC_MOVER, "rued" }, { ACC_MOVER, "gir" },
    { ACC_MOVER, "danz" }, { ACC_MOVER, "bail" }, { ACC_MOVER, "vag" }, { ACC_MOVER, "lleg" },
    { ACC_MOVER, "part" }, { ACC_MOVER, "sal" }, { ACC_MOVER, "entr" }, { ACC_MOVER, "segu" },
    { ACC_MOVER, "persig" }, { ACC_MOVER, "huy" }, { ACC_MOVER, "escap" }, { ACC_MOVER, "roz" },
    { ACC_MOVER, "busc" }, { ACC_MOVER, "ven" }, { ACC_MOVER, "vien" },
    { -1, NULL }
};

static int coincide_raiz(const char *pal, const char *raiz) {
    size_t lp = strlen(pal), lr = strlen(raiz);
    if (strcmp(pal, raiz) == 0) return 1;
    size_t min = lp < lr ? lp : lr;
    size_t c = 0;
    while (c < min && pal[c] == raiz[c]) c++;
    if (lr >= 5 && lp >= 4 && c >= 4 && c + 2 >= lr) return 1;
    if (lr >= 4 && lp >= lr + 1 && strncmp(pal, raiz, lr) == 0) return 1;
    if (lr == 3 && lp >= 3 && lp <= 5 && strncmp(pal, raiz, 3) == 0) return 1;
    return 0;
}

static int accion_de_verbo(const char *p) {
    for (int i = 0; raices_verbales[i].raiz; i++) {
        if (coincide_raiz(p, raices_verbales[i].raiz)) return raices_verbales[i].accion;
    }
    return ACC_NINGUNA;
}

static int terminacion_verbal(const char *p) {
    size_t lo = strlen(p);
    static const char *sufijos[] = {
        "aba", "aban", "aron", "ieron", "ando", "iendo", "aria", "iria", NULL
    };
    for (int i = 0; sufijos[i]; i++) {
        size_t ls = strlen(sufijos[i]);
        if (lo > ls && strcmp(p + lo - ls, sufijos[i]) == 0) return 1;
    }
    return 0;
}


static int agregar_palabra(Texto *t, const char *texto, const char *pleg, int clausula) {
    if (t->cantidad == t->capacidad) {
        int nueva = t->capacidad ? t->capacidad * 2 : 128;
        Palabra *datos = realloc(t->datos, (size_t)nueva * sizeof(Palabra));
        if (!datos) return -1;
        t->datos = datos;
        t->capacidad = nueva;
    }
    Palabra *p = &t->datos[t->cantidad++];
    memset(p, 0, sizeof *p);
    snprintf(p->texto, sizeof p->texto, "%s", texto);
    snprintf(p->pleg, sizeof p->pleg, "%s", pleg);
    p->clausula = clausula;
    p->accion = ACC_NINGUNA;
    return 0;
}

static int cerrar_palabra(Texto *t, Buffer *actual, int clausula) {
    if (actual->largo == 0) return 0;
    char texto[80], pleg[80];
    construir_palabra(actual->datos, actual->largo, texto, sizeof texto, pleg, sizeof pleg);
    buffer_liberar(actual);
    if (!texto[0]) return 0;
    return agregar_palabra(t, texto, pleg, clausula);
}

static int separar_texto(const unsigned char *datos, size_t largo, Texto *t) {
    memset(t, 0, sizeof *t);
    size_t i = 0;
    Buffer actual = {0};
    int clausula = 0;
    int verso_con_texto = 0;
    int linea_con_texto = 0;
    int en_estrofa = 0;
    int oracion = 1;
    int palabras_verso = 0;
    int fallo = 0;
    while (i < largo) {
        uint32_t cp;
        size_t antes = i;
        if (decodificar(datos, largo, &i, &cp) <= 0) { i = antes + 1; continue; }
        if (letra_cp(cp) || (cp >= '0' && cp <= '9')) {
            char bytes[8];
            size_t ob = 0;
            escribir_cp(bytes, sizeof bytes, &ob, cp);
            buffer_agregar(&actual, bytes, ob);
            verso_con_texto = 1;
            linea_con_texto = 1;
            continue;
        }
        int hubo_palabra = actual.largo > 0;
        if (cerrar_palabra(t, &actual, clausula)) fallo = 1;
        if (hubo_palabra) palabras_verso++;
        if (cp == '\n') {
            if (verso_con_texto) t->versos++;
            if (linea_con_texto) {
                if (!en_estrofa) { t->estrofas++; en_estrofa = 1; }
            } else if (en_estrofa) {
                en_estrofa = 0;
            }
            verso_con_texto = 0;
            linea_con_texto = 0;
            palabras_verso = 0;
            if (oracion) clausula++;
            oracion = 1;
        } else if (cp == '.' || cp == '!' || cp == '?' || cp == ';' || cp == ':') {
            clausula++;
            oracion = 1;
            if (palabras_verso >= 12) {
                if (verso_con_texto) t->versos++;
                verso_con_texto = 0;
                palabras_verso = 0;
            }
        } else if (cp == ',') {
            clausula++;
            oracion = 0;
            if (palabras_verso >= 18) {
                if (verso_con_texto) t->versos++;
                verso_con_texto = 0;
                palabras_verso = 0;
            }
        } else if (cp == 0x2014 || cp == 0x2026) {
            clausula++;
        }
    }
    if (cerrar_palabra(t, &actual, clausula)) fallo = 1;
    if (verso_con_texto) t->versos++;
    if (linea_con_texto && !en_estrofa) t->estrofas++;
    t->clausulas = clausula + 1;
    if (fallo) {
        free(t->datos);
        memset(t, 0, sizeof *t);
        return -1;
    }
    return 0;
}

static int es_determinante(const char *p) {
    static const char *det[] = {
        "el", "la", "los", "las", "un", "una", "unos", "unas", "lo", "al", "del",
        "su", "sus", "mi", "mis", "tu", "tus", "nuestro", "nuestra", "este", "esta",
        "estos", "estas", "ese", "esa", "esos", "esas", "aquel", "aquella", "cada",
        "todo", "toda", "todos", "todas", "otro", "otra", NULL
    };
    for (int i = 0; det[i]; i++) if (strcmp(p, det[i]) == 0) return 1;
    return 0;
}

static void clasificar_palabras(Texto *t, const Diccionario *dic) {
    int tras_articulo = 0;
    for (int i = 0; i < t->cantidad; i++) {
        Palabra *p = &t->datos[i];
        int era_articulo = tras_articulo;
        tras_articulo = es_determinante(p->pleg);
        if (es_negacion(p->pleg)) { p->tipo = PAL_NEG; continue; }
        if (es_vacia(p->pleg)) { p->tipo = PAL_VACIA; continue; }
        double v;
        int es_digito = p->pleg[0] >= '0' && p->pleg[0] <= '9';
        if (es_digito || valor_numero(p->pleg, &v) || valor_numero(p->texto, &v)) {
            p->tipo = PAL_NUM;
            p->numero = es_digito ? strtod(p->texto, NULL) : v;
            continue;
        }
        int categoria = 0;
        int conocida = 0;
        char lema_pleg[80] = "";
        if (dic) {
            Morfema m;
            analizar_morfema(dic, p->texto, 1, 1, &m);
            if (m.conocida) {
                conocida = 1;
                if (strcmp(m.categoria, "Verbo") == 0) categoria = 1;
                else if (strcmp(m.categoria, "Sustantivo") == 0) categoria = 2;
                else if (strcmp(m.categoria, "Adjetivo") == 0) categoria = 3;
                else if (strcmp(m.categoria, "Adverbio") == 0) categoria = 4;
                else if (strcmp(m.categoria, "Funcional") == 0) categoria = 5;
                char base[80];
                construir_palabra((const unsigned char *)m.lema, strlen(m.lema), base, sizeof base,
                                   lema_pleg, sizeof lema_pleg);
            }
        }
        if (!conocida) {
            p->tipo = PAL_DESCONOCIDA;
            continue;
        }
        if (categoria == 5) {
            p->tipo = PAL_VACIA;
            continue;
        }
        if (strcmp(p->pleg, "es") == 0 || strcmp(p->pleg, "son") == 0 || strcmp(p->pleg, "era") == 0 ||
            strcmp(p->pleg, "fue") == 0 || strcmp(p->pleg, "fueron") == 0 || strcmp(p->pleg, "ser") == 0 ||
            strcmp(p->pleg, "estar") == 0 || strcmp(p->pleg, "esta") == 0 || strcmp(p->pleg, "estan") == 0 ||
            strcmp(p->pleg, "estaba") == 0 || strcmp(p->pleg, "hay") == 0 || strcmp(p->pleg, "habia") == 0) {
            p->tipo = PAL_COPULA;
            p->accion = ACC_SER;
            continue;
        }
        if (strcmp(p->pleg, "culpable") == 0 || strcmp(p->pleg, "responsable") == 0 ||
            strcmp(p->pleg, "causa") == 0 || strcmp(p->pleg, "culpa") == 0) {
            p->tipo = PAL_VERBO;
            p->accion = ACC_CAUSAR;
            continue;
        }
        if (strcmp(p->pleg, "infinito") == 0 || strcmp(p->pleg, "infinita") == 0 ||
            strcmp(p->pleg, "eterno") == 0 || strcmp(p->pleg, "eterna") == 0 ||
            strcmp(p->pleg, "inmenso") == 0 || strcmp(p->pleg, "inmensa") == 0) {
            p->tipo = PAL_ADJ;
            continue;
        }
        int accion = accion_de_verbo(p->pleg);
        if (accion == ACC_NINGUNA && lema_pleg[0]) accion = accion_de_verbo(lema_pleg);
        double cr, cg, cb;
        int es_color = color_de(p->pleg, &cr, &cg, &cb);
        int verbo = 0;
        if (accion != ACC_NINGUNA && !era_articulo && !es_color && !es_adjetivo(p->pleg)) verbo = 1;
        else if (categoria == 1 && !es_color && !es_adjetivo(p->pleg) &&
                 (!era_articulo || terminacion_verbal(p->pleg))) verbo = 1;
        if (verbo) {
            p->tipo = PAL_VERBO;
            if (accion == ACC_NINGUNA) {
                uint64_t h = fnv64((const unsigned char *)p->pleg, strlen(p->pleg));
                p->accion = 1 + (int)(h % (ACC_SER - 1));
            } else p->accion = accion;
            if (p->accion == ACC_SER) p->tipo = PAL_COPULA;
            continue;
        }
        if (categoria == 4 || (strlen(p->pleg) > 5 && strcmp(p->pleg + strlen(p->pleg) - 5, "mente") == 0)) {
            p->tipo = PAL_ADV;
            continue;
        }
        double r, g, b;
        if (color_de(p->pleg, &r, &g, &b) || es_adjetivo(p->pleg) || categoria == 3) {
            p->tipo = PAL_ADJ;
            continue;
        }
        p->tipo = PAL_SUST;
    }
}

static double limitar_num(double v, double a, double b) {
    if (v < a) return a;
    if (v > b) return b;
    return v;
}

static void color_hsv(double h, double s, double v, double *r, double *g, double *b) {
    h = h - floor(h);
    double sector = h * 6.0;
    int i = (int)floor(sector);
    double f = sector - i;
    double p = v * (1.0 - s);
    double q = v * (1.0 - s * f);
    double t = v * (1.0 - s * (1.0 - f));
    double rr = v, gg = t, bb = p;
    switch (i % 6) {
        case 0: rr = v; gg = t; bb = p; break;
        case 1: rr = q; gg = v; bb = p; break;
        case 2: rr = p; gg = v; bb = t; break;
        case 3: rr = p; gg = q; bb = v; break;
        case 4: rr = t; gg = p; bb = v; break;
        default: rr = v; gg = p; bb = q; break;
    }
    *r = limitar_num(rr * 255.0, 0, 255);
    *g = limitar_num(gg * 255.0, 0, 255);
    *b = limitar_num(bb * 255.0, 0, 255);
}

static int buscar_entidad(Mundo *m, const char *pleg) {
    for (int i = 0; i < m->cantidad_entidades; i++) {
        if (strcmp(m->entidades[i].palabra, pleg) == 0) return i;
        char texto[80], plegado[80];
        construir_palabra((const unsigned char *)m->entidades[i].lema, strlen(m->entidades[i].lema), texto, sizeof texto, plegado, sizeof plegado);
        if (strcmp(plegado, pleg) == 0) return i;
    }
    return -1;
}

static int crear_entidad(Mundo *m, const char *texto, const char *pleg, const Diccionario *dic) {
    if (m->cantidad_entidades >= MUNDO_MAX_ENTIDADES) return -1;
    int idx = m->cantidad_entidades++;
    EntidadMundo *e = &m->entidades[idx];
    memset(e, 0, sizeof *e);
    snprintf(e->palabra, sizeof e->palabra, "%s", pleg);
    uint64_t h = fnv64((const unsigned char *)pleg, strlen(pleg));
    if (dic) {
        Morfema mf;
        analizar_morfema(dic, texto, 1, 1, &mf);
        snprintf(e->lema, sizeof e->lema, "%s", mf.lema[0] ? mf.lema : texto);
    } else snprintf(e->lema, sizeof e->lema, "%s", texto);
    double h1 = (double)((h >> 11) & 0xffff) / 65535.0;
    double h2 = (double)((h >> 27) & 0xffff) / 65535.0;
    double h3 = (double)((h >> 43) & 0x1fffff) / 2097151.0;
    double r = 0, g = 0, b = 0;
    color_hsv(h1, 0.5 + h2 * 0.45, 0.55 + h3 * 0.43, &r, &g, &b);
    e->forma = (int)((h >> 5) % FORMA_TOTAL);
    e->dominio = (int)((h >> 9) % 9);
    e->color[0] = r; e->color[1] = g; e->color[2] = b;
    e->tam = 0.26 + h2 * 0.72;
    e->x = 0.10 + ((double)((h >> 13) & 1023) / 1023.0) * 0.80;
    e->y = 0.12 + ((double)((h >> 23) & 1023) / 1023.0) * 0.76;
    e->z = 0.18 + ((double)((h >> 33) & 1023) / 1023.0) * 0.80;
    e->vida = 1.0;
    e->carga = ((double)((h >> 7) & 1023) / 1023.0) * 2.0 - 1.0;
    e->fase = ((double)((h >> 3) & 1023) / 1023.0) * 6.283185307179586;
    e->brillo = 0.45 + ((double)((h >> 41) & 1023) / 1023.0) * 1.25;
    e->velocidad = 0.35 + ((double)((h >> 31) & 1023) / 1023.0) * 1.9;
    e->caos = ((double)((h >> 19) & 1023) / 1023.0) * 1.6;
    e->armonia = ((double)((h >> 29) & 1023) / 1023.0);
    e->movimiento = 0.35 + ((double)((h >> 37) & 1023) / 1023.0) * 1.8;
    e->semilla = (int)(h & 0x7fffffff);
    return idx;
}

static void aplicar_modificador(EntidadMundo *e, const char *p) {
    double r, g, b;
    if (color_de(p, &r, &g, &b)) {
        e->color[0] = r; e->color[1] = g; e->color[2] = b;
        return;
    }
    if (strcmp(p, "oscuro") == 0 || strcmp(p, "oscura") == 0 || strcmp(p, "negro") == 0 ||
        strcmp(p, "negra") == 0 || strcmp(p, "apagado") == 0 || strcmp(p, "apagada") == 0) {
        e->color[0] *= 0.42; e->color[1] *= 0.42; e->color[2] *= 0.5;
        e->brillo *= 0.55;
    } else if (strcmp(p, "claro") == 0 || strcmp(p, "clara") == 0 || strcmp(p, "brillante") == 0 ||
               strcmp(p, "brillantes") == 0 || strcmp(p, "luminoso") == 0 || strcmp(p, "luminosa") == 0) {
        e->color[0] = e->color[0] * 0.65 + 255 * 0.35;
        e->color[1] = e->color[1] * 0.65 + 255 * 0.35;
        e->color[2] = e->color[2] * 0.65 + 255 * 0.35;
        e->brillo *= 1.55;
    } else if (strcmp(p, "grande") == 0 || strcmp(p, "grandes") == 0 || strcmp(p, "inmenso") == 0 ||
               strcmp(p, "inmensa") == 0 || strcmp(p, "enorme") == 0 || strcmp(p, "gigante") == 0) {
        e->tam *= 1.55;
        e->movimiento *= 0.85;
    } else if (strcmp(p, "pequeno") == 0 || strcmp(p, "pequena") == 0 || strcmp(p, "minusculo") == 0 ||
               strcmp(p, "minuscula") == 0 || strcmp(p, "diminuto") == 0 || strcmp(p, "diminuta") == 0) {
        e->tam *= 0.58;
        e->velocidad *= 1.2;
    } else if (strcmp(p, "infinito") == 0 || strcmp(p, "infinita") == 0 || strcmp(p, "eterno") == 0 ||
               strcmp(p, "eterna") == 0) {
        e->tam *= 1.18;
        e->armonia = 0.5 + e->armonia * 0.5;
    } else if (strcmp(p, "profundo") == 0 || strcmp(p, "profunda") == 0) {
        e->y = e->y * 0.5 + 0.42;
        e->tam *= 1.12;
        e->caos *= 0.85;
    } else if (strcmp(p, "alto") == 0 || strcmp(p, "alta") == 0) {
        e->tam *= 1.22;
        e->y = e->y * 0.65 + 0.22;
    } else if (strcmp(p, "lento") == 0 || strcmp(p, "lenta") == 0 || strcmp(p, "lentos") == 0 ||
               strcmp(p, "despacio") == 0 || strcmp(p, "suave") == 0 || strcmp(p, "suaves") == 0) {
        e->velocidad *= 0.45;
        e->movimiento *= 0.6;
    } else if (strcmp(p, "rapido") == 0 || strcmp(p, "rapida") == 0 || strcmp(p, "veloz") == 0 ||
               strcmp(p, "presto") == 0 || strcmp(p, "acelerado") == 0 || strcmp(p, "acelerada") == 0) {
        e->velocidad *= 1.85;
        e->movimiento *= 1.35;
    } else if (strcmp(p, "caotico") == 0 || strcmp(p, "caotica") == 0 || strcmp(p, "salvaje") == 0 ||
               strcmp(p, "salvajes") == 0 || strcmp(p, "voraz") == 0) {
        e->caos *= 1.7;
        e->velocidad *= 1.25;
        e->brillo *= 1.15;
    } else if (strcmp(p, "armonico") == 0 || strcmp(p, "armonica") == 0 || strcmp(p, "sereno") == 0 ||
               strcmp(p, "serena") == 0 || strcmp(p, "ordenado") == 0 || strcmp(p, "ordenada") == 0) {
        e->caos *= 0.45;
        e->armonia = 0.5 + e->armonia * 0.5;
    } else if (strcmp(p, "estatico") == 0 || strcmp(p, "estatica") == 0 || strcmp(p, "inmovil") == 0 ||
               strcmp(p, "quieto") == 0 || strcmp(p, "quieta") == 0) {
        e->movimiento *= 0.2;
        e->velocidad *= 0.35;
        e->caos *= 0.4;
    } else if (strcmp(p, "vivo") == 0 || strcmp(p, "viva") == 0 || strcmp(p, "dinamico") == 0 ||
               strcmp(p, "dinamica") == 0 || strcmp(p, "vibrante") == 0) {
        e->movimiento *= 1.55;
        e->velocidad *= 1.3;
        e->brillo *= 1.2;
    } else if (strcmp(p, "intenso") == 0 || strcmp(p, "intensa") == 0) {
        e->brillo *= 1.45;
        e->caos *= 1.2;
        e->movimiento *= 1.2;
    } else if (strcmp(p, "tenue") == 0 || strcmp(p, "tenues") == 0 || strcmp(p, "opaco") == 0 ||
               strcmp(p, "opaca") == 0 || strcmp(p, "transparente") == 0 || strcmp(p, "sutil") == 0) {
        e->brillo *= 0.65;
        e->color[0] *= 0.75; e->color[1] *= 0.75; e->color[2] *= 0.75;
    } else if (strcmp(p, "denso") == 0 || strcmp(p, "densa") == 0 || strcmp(p, "densos") == 0 ||
               strcmp(p, "densas") == 0) {
        e->caos *= 1.25;
        e->tam *= 1.08;
    } else if (strcmp(p, "frio") == 0 || strcmp(p, "fria") == 0 || strcmp(p, "frias") == 0 ||
               strcmp(p, "frios") == 0) {
        e->color[0] *= 0.72; e->color[2] = e->color[2] * 0.7 + 70;
        e->velocidad *= 0.85;
    } else if (strcmp(p, "calido") == 0 || strcmp(p, "calida") == 0 || strcmp(p, "calidos") == 0 ||
               strcmp(p, "calidas") == 0) {
        e->color[0] = e->color[0] * 0.7 + 75; e->color[2] *= 0.72;
        e->brillo *= 1.1;
    }
    e->tam = limitar_num(e->tam, 0.05, 3.0);
    e->brillo = limitar_num(e->brillo, 0.12, 4.0);
    e->velocidad = limitar_num(e->velocidad, 0.08, 6.0);
    e->caos = limitar_num(e->caos, 0.0, 4.0);
    e->armonia = limitar_num(e->armonia, 0.0, 1.0);
    e->movimiento = limitar_num(e->movimiento, 0.05, 4.0);
    e->x = limitar_num(e->x, 0.04, 0.96);
    e->y = limitar_num(e->y, 0.06, 0.94);
}

static void registrar_regla(Mundo *m, int accion, int entidad, int objetivo, int causa_de,
                            double fuerza, double extension, int frecuencia) {
    if (m->cantidad_reglas >= MUNDO_MAX_REGLAS || entidad < 0) return;
    for (int i = 0; i < m->cantidad_reglas; i++) {
        ReglaMundo *v = &m->reglas[i];
        if (v->accion == accion && v->entidad == entidad && v->objetivo == objetivo && v->causa_de == causa_de) {
            v->fuerza = v->fuerza + fuerza * 0.5;
            if (v->fuerza > 2.6) v->fuerza = 2.6;
            if (extension > v->extension) v->extension = extension;
            return;
        }
    }
    ReglaMundo *r = &m->reglas[m->cantidad_reglas++];
    r->accion = accion;
    r->entidad = entidad;
    r->objetivo = objetivo;
    r->causa_de = causa_de;
    r->fuerza = fuerza;
    r->extension = extension;
    r->frecuencia = frecuencia;
}

static int accion_invertible(int accion) {
    if (accion == ACC_NACER) return ACC_DESVANECER;
    if (accion == ACC_DESVANECER) return ACC_NACER;
    if (accion == ACC_UNIR) return ACC_SEPARAR;
    if (accion == ACC_SEPARAR) return ACC_UNIR;
    if (accion == ACC_BRILLAR) return ACC_DESVANECER;
    if (accion == ACC_MOVER) return ACC_NINGUNA;
    return accion;
}

static void construir_hash(Mundo *m, Buffer *salida) {
    char linea[512];
    snprintf(linea, sizeof linea, "MUNDO1\nentidades=%d\nreglas=%d\nversos=%d\nestrofas=%d\npalabras=%d\nsilabas=%d\n",
             m->cantidad_entidades, m->cantidad_reglas, m->versos, m->estrofas, m->palabras, m->silabas);
    buffer_agregar(salida, linea, strlen(linea));
    for (int i = 0; i < m->cantidad_entidades; i++) {
        const EntidadMundo *e = &m->entidades[i];
        snprintf(linea, sizeof linea,
                 "E %d %s %s %d %d %.6f %.6f %.6f %.6f %.6f %.3f %.3f %.3f %.3f %.5f %.5f %.5f %.5f %.5f %d\n",
                 i, e->palabra, e->lema, e->forma, e->dominio, e->x, e->y, e->z, e->tam, e->brillo,
                 e->color[0], e->color[1], e->color[2], e->vida, e->velocidad, e->caos, e->armonia,
                 e->movimiento, e->fase, e->semilla);
        buffer_agregar(salida, linea, strlen(linea));
    }
    for (int i = 0; i < m->cantidad_reglas; i++) {
        const ReglaMundo *r = &m->reglas[i];
        snprintf(linea, sizeof linea, "R %d %d %d %d %.6f %.6f %d\n",
                 r->accion, r->entidad, r->objetivo, r->causa_de, r->fuerza, r->extension, r->frecuencia);
        buffer_agregar(salida, linea, strlen(linea));
    }
}

int analizar_mundo(const unsigned char *datos, size_t largo, const Diccionario *dic, Mundo *m, Diagnostico *d) {
    memset(m, 0, sizeof *m);
    Buffer normalizado = {0};
    Diagnostico diag;
    memset(&diag, 0, sizeof diag);
    const unsigned char *texto = datos;
    size_t ntexto = largo;
    if (normalizar_nfc(datos, largo, &normalizado, &diag) == 0) {
        texto = normalizado.datos;
        ntexto = normalizado.largo;
    }
    Texto t;
    if (separar_texto(texto, ntexto, &t)) {
        buffer_liberar(&normalizado);
        snprintf(d->codigo, sizeof d->codigo, "ERR_PRS_02");
        d->linea = 1; d->columna = 1;
        snprintf(d->ayuda, sizeof d->ayuda, "Sin memoria para analizar el poema.");
        return -1;
    }
    buffer_liberar(&normalizado);
    if (t.cantidad == 0) {
        snprintf(d->codigo, sizeof d->codigo, "ERR_PRS_01");
        d->linea = 1; d->columna = 1;
        snprintf(d->ayuda, sizeof d->ayuda, "Escribí al menos una palabra en el poema.");
        free(t.datos);
        return -1;
    }
    clasificar_palabras(&t, dic);
    m->versos = t.versos;
    m->estrofas = t.estrofas ? t.estrofas : 1;
    m->palabras = t.cantidad;
    for (int i = 0; i < t.cantidad; i++) {
        int s = 1;
        silabear(t.datos[i].texto, &s, NULL);
        m->silabas += s;
    }
    int *ent_de_pal = calloc((size_t)(t.cantidad > 0 ? t.cantidad : 1), sizeof(int));
    if (!ent_de_pal) {
        free(t.datos);
        snprintf(d->codigo, sizeof d->codigo, "ERR_PRS_02");
        d->linea = 1; d->columna = 1;
        snprintf(d->ayuda, sizeof d->ayuda, "Sin memoria para analizar el poema.");
        return -1;
    }
    for (int i = 0; i < t.cantidad; i++) ent_de_pal[i] = -1;
    int ultimo_sujeto = -1;
    int ultima_regla = -1;
    int cursor_clausula = 0;
    for (int c = 0; c < t.clausulas; c++) {
        while (cursor_clausula < t.cantidad && t.datos[cursor_clausula].clausula < c) cursor_clausula++;
        int inicio = cursor_clausula;
        while (cursor_clausula < t.cantidad && t.datos[cursor_clausula].clausula == c) cursor_clausula++;
        int fin = cursor_clausula;
        if (inicio >= fin) continue;
        int negacion = 0;
        double velocidad = 1.0, extension = 1.0, fuerza_mod = 1.0;
        for (int i = inicio; i < fin; i++) {
            Palabra *p = &t.datos[i];
            if (p->tipo == PAL_NEG) negacion = 1;
            if (p->tipo == PAL_ADV || p->tipo == PAL_VACIA) {
                const char *s = p->pleg;
                if (strcmp(s, "infinito") == 0 || strcmp(s, "infinitamente") == 0 || strcmp(s, "eternamente") == 0 ||
                    strcmp(s, "siempre") == 0 || strcmp(s, "inmenso") == 0) extension = 4.0;
                if (strcmp(s, "lentamente") == 0 || strcmp(s, "despacio") == 0 || strcmp(s, "suave") == 0 ||
                    strcmp(s, "suavemente") == 0) velocidad *= 0.55;
                if (strcmp(s, "rapido") == 0 || strcmp(s, "rapidamente") == 0 || strcmp(s, "veloz") == 0 ||
                    strcmp(s, "presto") == 0) velocidad *= 1.7;
                if (strcmp(s, "mucho") == 0 || strcmp(s, "profundamente") == 0 || strcmp(s, "intensamente") == 0)
                    fuerza_mod *= 1.45;
            }
            if (p->tipo == PAL_ADJ) {
                if (strcmp(p->pleg, "infinito") == 0 || strcmp(p->pleg, "infinita") == 0 ||
                    strcmp(p->pleg, "eterno") == 0 || strcmp(p->pleg, "eterna") == 0 ||
                    strcmp(p->pleg, "inmenso") == 0 || strcmp(p->pleg, "inmensa") == 0) extension = 4.0;
            }
        }
        for (int i = inicio; i < fin; i++) {
            Palabra *p = &t.datos[i];
            if (p->tipo == PAL_SUST) {
                int ent = buscar_entidad(m, p->pleg);
                if (ent < 0) ent = crear_entidad(m, p->texto, p->pleg, dic);
                ent_de_pal[i] = ent;
            }
        }
        for (int i = inicio; i < fin; i++) {
            Palabra *p = &t.datos[i];
            if (p->tipo != PAL_ADJ && p->tipo != PAL_NUM) continue;
            int objetivo = -1;
            for (int j = i - 1; j >= inicio; j--) if (ent_de_pal[j] >= 0) { objetivo = ent_de_pal[j]; break; }
            if (objetivo < 0) for (int j = i + 1; j < fin; j++) if (ent_de_pal[j] >= 0) { objetivo = ent_de_pal[j]; break; }
            if (objetivo >= 0) {
                if (p->tipo == PAL_ADJ) aplicar_modificador(&m->entidades[objetivo], p->pleg);
                else if (p->numero > 0) {
                    double factor = 0.7 + (p->numero > 12 ? 12 : p->numero) * 0.08;
                    m->entidades[objetivo].tam *= factor;
                }
            }
        }
        for (int i = inicio; i < fin; i++) {
            Palabra *p = &t.datos[i];
            if (p->tipo != PAL_COPULA && p->tipo != PAL_VERBO) continue;
            int accion = p->accion;
            int sujeto = -1;
            for (int j = i - 1; j >= inicio; j--) if (ent_de_pal[j] >= 0) { sujeto = ent_de_pal[j]; break; }
            if (sujeto < 0) for (int j = i + 1; j < fin; j++) if (ent_de_pal[j] >= 0) { sujeto = ent_de_pal[j]; break; }
            if (sujeto < 0 && accion != ACC_SER) {
                sujeto = crear_entidad(m, p->texto, p->pleg, dic);
            }
            if (accion != ACC_SER && sujeto < 0) continue;
            if (accion == ACC_SER) {
                int hay_culpable = 0;
                for (int j = inicio; j < fin; j++) {
                    if (t.datos[j].tipo == PAL_VERBO && t.datos[j].accion == ACC_CAUSAR) {
                        hay_culpable = 1;
                    }
                }
                if (hay_culpable && sujeto >= 0) {
                    uint64_t h = fnv64((const unsigned char *)m->entidades[sujeto].palabra, strlen(m->entidades[sujeto].palabra));
                    registrar_regla(m, ACC_CAUSAR, sujeto, ultimo_sujeto, ultima_regla, 1.0 * velocidad,
                                    extension, 110 + (int)(h % 220));
                    int ya = 0;
                    for (int k = 0; k < m->cantidad_reglas; k++) {
                        if (m->reglas[k].entidad == sujeto && m->reglas[k].accion != ACC_CAUSAR && m->reglas[k].accion != ACC_SER) ya = 1;
                    }
                    if (!ya) {
                        int extra = 1 + (int)((unsigned)m->entidades[sujeto].semilla % (unsigned)(ACC_SER - 1));
                        registrar_regla(m, extra, sujeto, -1, -1, 1.1 * velocidad, extension, 120 + (int)(h % 220));
                    }
                    if (m->cantidad_reglas > 0) ultima_regla = m->cantidad_reglas - 1;
                }
                continue;
            }
            if (accion == ACC_CAUSAR) continue;
            int objetivo = -1;
            int hay_prep = 0;
            for (int j = i + 1; j < fin; j++) {
                const char *pj = t.datos[j].pleg;
                if (t.datos[j].tipo == PAL_VACIA &&
                    (strcmp(pj, "en") == 0 || strcmp(pj, "a") == 0 || strcmp(pj, "de") == 0 ||
                     strcmp(pj, "con") == 0 || strcmp(pj, "por") == 0 || strcmp(pj, "para") == 0 ||
                     strcmp(pj, "sin") == 0 || strcmp(pj, "sobre") == 0 || strcmp(pj, "bajo") == 0 ||
                     strcmp(pj, "entre") == 0 || strcmp(pj, "hacia") == 0 || strcmp(pj, "hasta") == 0 ||
                     strcmp(pj, "desde") == 0 || strcmp(pj, "contra") == 0)) hay_prep = 1;
                if (ent_de_pal[j] >= 0 && ent_de_pal[j] != sujeto) {
                    if (!hay_prep) objetivo = ent_de_pal[j];
                    break;
                }
            }
            if (negacion) {
                int inv = accion_invertible(accion);
                if (inv != ACC_NINGUNA) accion = inv;
            }
            uint64_t h = fnv64((const unsigned char *)m->entidades[sujeto].palabra, strlen(m->entidades[sujeto].palabra));
            double fuerza = (0.75 + (double)(h % 100) / 100.0 * 0.5) * velocidad * fuerza_mod;
            int frec = 110 + (int)((h >> 12) % 330) + (int)(accion * 17);
            registrar_regla(m, accion, sujeto, objetivo, -1, fuerza, extension, frec);
            ultima_regla = m->cantidad_reglas - 1;
            ultimo_sujeto = sujeto;
        }
        for (int i = inicio; i < fin; i++) {
            Palabra *p = &t.datos[i];
            if (p->tipo == PAL_VERBO && p->accion == ACC_CAUSAR && p->pleg[0] != 0) {
                int sujeto = -1;
                for (int j = i - 1; j >= inicio; j--) if (ent_de_pal[j] >= 0) { sujeto = ent_de_pal[j]; break; }
                if (sujeto >= 0) {
                    int ya = 0;
                    for (int k = 0; k < m->cantidad_reglas; k++) if (m->reglas[k].entidad == sujeto && m->reglas[k].accion == ACC_CAUSAR) ya = 1;
                    if (!ya) {
                        uint64_t h = fnv64((const unsigned char *)m->entidades[sujeto].palabra, strlen(m->entidades[sujeto].palabra));
                        registrar_regla(m, ACC_CAUSAR, sujeto, ultimo_sujeto, ultima_regla, velocidad, extension, 120 + (int)(h % 200));
                        int extra = 1 + (int)((unsigned)m->entidades[sujeto].semilla % (unsigned)(ACC_SER - 1));
                        registrar_regla(m, extra, sujeto, -1, -1, velocidad, extension, 100 + (int)(h % 140));
                        ultima_regla = m->cantidad_reglas - 1;
                    }
                }
            }
        }
    }
    if (m->cantidad_reglas == 0) {
        for (int i = 0; i < m->cantidad_entidades; i++) {
            EntidadMundo *e = &m->entidades[i];
            int accion = 1 + (int)((unsigned)e->semilla % (unsigned)(ACC_SER - 1));
            registrar_regla(m, accion, i, -1, -1, 1.0, 1.0, 140 + (e->semilla % 260));
        }
    }
    for (int i = 0; i < m->cantidad_entidades; i++) {
        int tiene = 0;
        for (int k = 0; k < m->cantidad_reglas; k++) if (m->reglas[k].entidad == i) tiene = 1;
        if (!tiene) {
            EntidadMundo *e = &m->entidades[i];
            int accion = 1 + (int)((unsigned)e->semilla % (unsigned)(ACC_SER - 1));
            registrar_regla(m, accion, i, -1, -1, 0.8, 1.0, 140 + (e->semilla % 220));
        }
    }
    m->cuadros = m->versos * 8;
    if (m->cuadros < 18) m->cuadros = 18;
    if (m->cuadros > 36) m->cuadros = 36;
    m->muestras = 44100 * 2;
    Buffer plan = {0};
    construir_hash(m, &plan);
    sha256_hex(plan.datos, plan.largo, m->hash);
    uint64_t h = fnv64((const unsigned char *)m->hash, 64);
    m->semilla = (int)(h & 0x7fffffff);
    buffer_liberar(&plan);
    free(ent_de_pal);
    free(t.datos);
    return 0;
}

int serializar_mundo(const Mundo *m, Buffer *salida) {
    const char magia[9] = "PROSPLN1";
    uint32_t tam = (uint32_t)sizeof(Mundo);
    if (buffer_agregar(salida, magia, 8)) return -1;
    if (buffer_agregar(salida, &tam, sizeof tam)) return -1;
    if (buffer_agregar(salida, m, sizeof *m)) return -1;
    return 0;
}

int deserializar_mundo(const unsigned char *datos, size_t largo, Mundo *m) {
    if (largo != 8 + sizeof(uint32_t) + sizeof(Mundo) || memcmp(datos, "PROSPLN1", 8) != 0) return -1;
    uint32_t tam;
    memcpy(&tam, datos + 8, sizeof tam);
    if (tam != (uint32_t)sizeof(Mundo)) return -1;
    memcpy(m, datos + 12, sizeof *m);
    if (m->cantidad_entidades < 0 || m->cantidad_entidades > MUNDO_MAX_ENTIDADES) return -1;
    if (m->cantidad_reglas < 0 || m->cantidad_reglas > MUNDO_MAX_REGLAS) return -1;
    if (m->versos < 0 || m->versos > 1000000 || m->estrofas < 0 || m->estrofas > 1000000) return -1;
    if (m->palabras < 0 || m->palabras > 10000000 || m->silabas < 0 || m->silabas > 100000000) return -1;
    if (m->cuadros < 1 || m->cuadros > 3600 || m->muestras < 1 || m->muestras > 44100 * 60) return -1;
    if (m->hash[64] != 0) return -1;
    for (int i = 0; i < 64; i++) {
        unsigned char c = (unsigned char)m->hash[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return -1;
    }
    for (int i = 0; i < m->cantidad_entidades; i++) {
        const EntidadMundo *e = &m->entidades[i];
        if (e->forma < 0 || e->forma >= FORMA_TOTAL) return -1;
        if (e->dominio < 0 || e->dominio > 8) return -1;
        if (!isfinite(e->x) || !isfinite(e->y) || !isfinite(e->z) || !isfinite(e->tam) ||
            !isfinite(e->vida) || !isfinite(e->carga) || !isfinite(e->fase) ||
            !isfinite(e->brillo) || !isfinite(e->velocidad) || !isfinite(e->caos) ||
            !isfinite(e->armonia) || !isfinite(e->movimiento)) return -1;
        if (e->x < -2 || e->x > 2 || e->y < -2 || e->y > 2 || e->z < -2 || e->z > 2) return -1;
        if (e->tam <= 0 || e->tam > 8) return -1;
        if (e->brillo < 0 || e->brillo > 8 || e->velocidad < 0 || e->velocidad > 16 ||
            e->caos < 0 || e->caos > 8 || e->armonia < 0 || e->armonia > 1 ||
            e->movimiento < 0 || e->movimiento > 8) return -1;
        for (int c = 0; c < 3; c++) {
            if (!isfinite(e->color[c]) || e->color[c] < 0 || e->color[c] > 300) return -1;
        }
        if (!e->palabra[0] || e->palabra[79] != 0 || e->lema[79] != 0) return -1;
    }
    for (int i = 0; i < m->cantidad_reglas; i++) {
        const ReglaMundo *r = &m->reglas[i];
        if (r->accion <= ACC_NINGUNA || r->accion >= ACC_TOTAL) return -1;
        if (r->entidad < 0 || r->entidad >= m->cantidad_entidades) return -1;
        if (r->objetivo < -1 || r->objetivo >= m->cantidad_entidades) return -1;
        if (r->causa_de < -1 || r->causa_de >= m->cantidad_reglas) return -1;
        if (!isfinite(r->fuerza) || !isfinite(r->extension)) return -1;
        if (r->fuerza < 0 || r->fuerza > 8 || r->extension < 0 || r->extension > 16) return -1;
        if (r->frecuencia < 20 || r->frecuencia > 20000) return -1;
    }
    return 0;
}

static const char *nombre_forma(int f) {
    static const char *nombres[] = { "gen0", "gen1", "gen2", "gen3", "gen4", "gen5", "gen6" };
    if (f < 0 || f >= FORMA_TOTAL) return "gen";
    return nombres[f];
}

static const char *nombre_accion(int a) {
    static const char *nombres[] = {
        "silencio", "desvanecer", "nacer", "mover", "ondular", "brillar",
        "sonar", "unir", "separar", "transformar", "pensar", "causar", "ser"
    };
    if (a < 0 || a >= ACC_TOTAL) return "accion";
    return nombres[a];
}

void describir_mundo(const Mundo *m, Buffer *salida) {
    char linea[512];
    snprintf(linea, sizeof linea,
             "Poema: %d versos, %d estrofas, %d palabras, %d silabas\nPlan SHA-256: %s\nSemilla: %d\n",
             m->versos, m->estrofas, m->palabras, m->silabas, m->hash, m->semilla);
    buffer_agregar(salida, linea, strlen(linea));
    snprintf(linea, sizeof linea, "Entidades (%d):\n", m->cantidad_entidades);
    buffer_agregar(salida, linea, strlen(linea));
    for (int i = 0; i < m->cantidad_entidades; i++) {
        const EntidadMundo *e = &m->entidades[i];
        snprintf(linea, sizeof linea,
                 "  %s: forma=%s dominio=%d tam=%.2f color=(%.0f,%.0f,%.0f) luz=%.2f pos=(%.2f,%.2f)\n",
                 e->palabra, nombre_forma(e->forma), e->dominio, e->tam, e->color[0], e->color[1],
                 e->color[2], e->carga, e->x, e->y);
        buffer_agregar(salida, linea, strlen(linea));
    }
    snprintf(linea, sizeof linea, "Acciones (%d):\n", m->cantidad_reglas);
    buffer_agregar(salida, linea, strlen(linea));
    for (int i = 0; i < m->cantidad_reglas; i++) {
        const ReglaMundo *r = &m->reglas[i];
        snprintf(linea, sizeof linea, "  %s -> %s", nombre_accion(r->accion),
                 r->entidad >= 0 ? m->entidades[r->entidad].palabra : "nada");
        buffer_agregar(salida, linea, strlen(linea));
        if (r->objetivo >= 0) {
            snprintf(linea, sizeof linea, " sobre %s", m->entidades[r->objetivo].palabra);
            buffer_agregar(salida, linea, strlen(linea));
        }
        if (r->causa_de >= 0 && r->causa_de < m->cantidad_reglas) {
            const ReglaMundo *rc = &m->reglas[r->causa_de];
            snprintf(linea, sizeof linea, " (causa de %s -> %s)", nombre_accion(rc->accion),
                     rc->entidad >= 0 ? m->entidades[rc->entidad].palabra : "nada");
            buffer_agregar(salida, linea, strlen(linea));
        }
        snprintf(linea, sizeof linea, " fuerza=%.2f extension=%.2f frecuencia=%d\n", r->fuerza, r->extension, r->frecuencia);
        buffer_agregar(salida, linea, strlen(linea));
    }
    snprintf(linea, sizeof linea, "Cuadros: %d; muestras de audio: %d\n", m->cuadros, m->muestras);
    buffer_agregar(salida, linea, strlen(linea));
}
