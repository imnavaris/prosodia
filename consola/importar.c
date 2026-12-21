#include "mundo.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { CT_EOF = 0, CT_ID, CT_NUM, CT_STR, CT_SYM };

typedef struct {
    int tipo;
    char texto[160];
} Ficha;

typedef struct {
    Ficha *f;
    size_t n, cap;
} Cinta;

typedef struct {
    const char *lineas[4];
} Estrofa;

static void agregar_ficha(Cinta *c, int tipo, const char *texto, size_t largo) {
    if (c->n == c->cap) {
        c->cap = c->cap ? c->cap * 2 : 256;
        c->f = realloc(c->f, c->cap * sizeof(Ficha));
        if (!c->f) exit(1);
    }
    Ficha *f = &c->f[c->n++];
    f->tipo = tipo;
    if (largo >= sizeof f->texto) largo = sizeof f->texto - 1;
    memcpy(f->texto, texto, largo);
    f->texto[largo] = 0;
}

static void analizar_c(const unsigned char *s, size_t n, Cinta *c) {
    memset(c, 0, sizeof *c);
    size_t i = 0;
    while (i < n) {
        unsigned char ch = s[i];
        if (ch == '\n' || ch == ' ' || ch == '\t' || ch == '\r') { i++; continue; }
        if (ch == '/' && i + 1 < n && s[i + 1] == '/') {
            while (i < n && s[i] != '\n') i++;
            continue;
        }
        if (ch == '/' && i + 1 < n && s[i + 1] == '*') {
            i += 2;
            while (i + 1 < n && !(s[i] == '*' && s[i + 1] == '/')) i++;
            if (i + 1 < n) i += 2;
            continue;
        }
        if (ch == '#') {
            while (i < n && s[i] != '\n') i++;
            continue;
        }
        if (isdigit(ch)) {
            size_t ini = i;
            while (i < n && (isdigit(s[i]) || s[i] == '.')) i++;
            agregar_ficha(c, CT_NUM, (const char *)s + ini, i - ini);
            continue;
        }
        if (ch == '"' || ch == '\'') {
            unsigned char fin = ch;
            i++;
            size_t ini = i;
            while (i < n && s[i] != fin) {
                if (s[i] == '\\' && i + 1 < n) i++;
                i++;
            }
            agregar_ficha(c, CT_STR, (const char *)s + ini, i - ini);
            if (i < n) i++;
            continue;
        }
        if (isalpha(ch) || ch == '_') {
            size_t ini = i;
            while (i < n && (isalnum(s[i]) || s[i] == '_')) i++;
            agregar_ficha(c, CT_ID, (const char *)s + ini, i - ini);
            continue;
        }
        char dos[3] = { (char)ch, 0, 0 };
        if (i + 1 < n) {
            char b = (char)s[i + 1];
            if ((ch == '=' && b == '=') || (ch == '!' && b == '=') || (ch == '<' && b == '=') ||
                (ch == '>' && b == '=') || (ch == '&' && b == '&') || (ch == '|' && b == '|') ||
                (ch == '+' && b == '+') || (ch == '-' && b == '-') || (ch == '+' && b == '=') ||
                (ch == '-' && b == '=') || (ch == '*' && b == '=') || (ch == '/' && b == '=') ||
                (ch == '-' && b == '>')) {
                dos[1] = b;
                i += 2;
                agregar_ficha(c, CT_SYM, dos, 2);
                continue;
            }
        }
        i++;
        agregar_ficha(c, CT_SYM, dos, 1);
    }
    agregar_ficha(c, CT_EOF, "", 0);
}

static uint64_t fnv64(const unsigned char *datos, size_t largo) {
    uint64_t h = 1469598103934665603ULL;
    for (size_t i = 0; i < largo; i++) {
        h ^= datos[i];
        h *= 1099511628211ULL;
    }
    return h;
}

static int id_igual(const Ficha *f, const char *s) {
    return f->tipo == CT_ID && strcmp(f->texto, s) == 0;
}

static int sim_igual(const Ficha *f, const char *s) {
    return f->tipo == CT_SYM && strcmp(f->texto, s) == 0;
}

static int es_tipo_c(const char *s) {
    return strcmp(s, "int") == 0 || strcmp(s, "long") == 0 || strcmp(s, "short") == 0 ||
           strcmp(s, "char") == 0 || strcmp(s, "float") == 0 || strcmp(s, "double") == 0 ||
           strcmp(s, "unsigned") == 0 || strcmp(s, "signed") == 0 || strcmp(s, "void") == 0 ||
           strcmp(s, "const") == 0 || strcmp(s, "static") == 0 || strcmp(s, "size_t") == 0 ||
           strcmp(s, "bool") == 0;
}

typedef struct {
    int funciones;
    int recursivas;
    int bucles;
    int ramas;
    int espacios;
    int cuentas;
    int voces;
} Rasgos;

static Rasgos leer_rasgos(const Cinta *c) {
    Rasgos r;
    memset(&r, 0, sizeof r);
    int prof = 0;
    for (size_t i = 0; i < c->n; i++) {
        const Ficha *f = &c->f[i];
        if (sim_igual(f, "{")) { prof++; continue; }
        if (sim_igual(f, "}")) { if (prof > 0) prof--; continue; }
        if (id_igual(f, "for") || id_igual(f, "while") || id_igual(f, "do")) r.bucles++;
        if (id_igual(f, "if")) r.ramas++;
        if (id_igual(f, "printf") || id_igual(f, "puts") || id_igual(f, "putchar")) r.voces++;
        if (f->tipo == CT_STR) r.voces++;
        if (f->tipo == CT_SYM && (strcmp(f->texto, "+") == 0 || strcmp(f->texto, "-") == 0 ||
                                  strcmp(f->texto, "*") == 0 || strcmp(f->texto, "/") == 0 ||
                                  strcmp(f->texto, "%") == 0)) r.cuentas++;
        if (f->tipo == CT_SYM && strcmp(f->texto, "[") == 0) r.espacios++;
        if (prof == 0 && f->tipo == CT_ID && i + 1 < c->n && c->f[i + 1].tipo == CT_SYM &&
            strcmp(c->f[i + 1].texto, "(") == 0) {
            size_t j = i + 2;
            int par = 1;
            while (j < c->n && par > 0) {
                if (sim_igual(&c->f[j], "(")) par++;
                else if (sim_igual(&c->f[j], ")")) par--;
                j++;
            }
            if (j < c->n && sim_igual(&c->f[j], "{")) {
                int es_funcion = 1;
                for (size_t k = i; k > 0; k--) {
                    const Ficha *prev = &c->f[k - 1];
                    if (sim_igual(prev, ";") || sim_igual(prev, "}") || sim_igual(prev, "{")) break;
                    if (prev->tipo == CT_ID && id_igual(prev, "struct")) { es_funcion = 0; break; }
                }
                size_t comienzo = i;
                while (comienzo > 0 && !sim_igual(&c->f[comienzo - 1], ";") &&
                       !sim_igual(&c->f[comienzo - 1], "}") &&
                       !sim_igual(&c->f[comienzo - 1], "{") && comienzo + 16 > i) comienzo--;
                int tiene_tipo = 0;
                for (size_t k = comienzo; k < i; k++) {
                    if (c->f[k].tipo == CT_ID && (es_tipo_c(c->f[k].texto) || c->f[k].texto[0] == '_')) tiene_tipo = 1;
                }
                if (es_funcion && tiene_tipo) {
                    r.funciones++;
                    size_t cuerpo = j + 1;
                    int prof2 = 1;
                    while (cuerpo < c->n && prof2 > 0) {
                        if (sim_igual(&c->f[cuerpo], "{")) prof2++;
                        else if (sim_igual(&c->f[cuerpo], "}")) prof2--;
                        if (sim_igual(&c->f[cuerpo], "(") && cuerpo > 0 && c->f[cuerpo - 1].tipo == CT_ID &&
                            strcmp(c->f[cuerpo - 1].texto, f->texto) == 0) {
                            r.recursivas++;
                            break;
                        }
                        cuerpo++;
                    }
                }
            }
        }
    }
    return r;
}

static const Estrofa aperturas[] = {
    { { "La luz se inclina sobre el papel.",
        "Algo respira detrás de la forma,",
        "y el aire guarda, sin saberlo,",
        "la huella tibia de una palabra." } },
    { { "Despierta el verso en la penumbra.",
        "Una materia sueña con su nombre,",
        "y en el borde del día se dibuja",
        "el pulso lento de lo que aún no existe." } },
    { { "Cruza el silencio una presencia.",
        "La página respira como un campo",
        "donde la noche siembra sus raíces",
        "y amanece una música sin dueño." } }
};

static const Estrofa espejos[] = {
    { { "Un espejo pronuncia su propio nombre,",
        "se busca en otro espejo y se encuentra,",
        "y en cada regreso pierde un poco",
        "hasta que el eco aprende la respuesta." } },
    { { "La voz se llama a sí misma en la niebla,",
        "cada palabra engendra su distancia,",
        "y al fondo del silencio otra voz",
        "repite el gesto de nombrar el mundo." } }
};

static const Estrofa ruedas[] = {
    { { "La rueda insiste, gira y vuelve",
        "como una marea que no sabe rendirse,",
        "en torno al mismo centro, paso a paso,",
        "el tiempo labra su paciencia de agua." } },
    { { "Una y otra vez la lluvia escribe",
        "la misma carta sobre las ventanas,",
        "el péndulo sostiene su vaivén",
        "y el mundo aprende a no quedarse quieto." } }
};

static const Estrofa caminos[] = {
    { { "Dos caminos se abren bajo la lluvia:",
        "uno se queda, el otro se aleja,",
        "la noche elige sin querer el rumbo",
        "y una sombra cruza el umbral." } },
    { { "En la mitad del verso hay una puerta",
        "que sólo se abre hacia un costado,",
        "el aire duda, tiembla y se decide,",
        "y el paisaje cambia de memoria." } }
};

static const Estrofa jardines[] = {
    { { "Hay un jardín de casillas dormidas",
        "donde la luz ordena sus monedas,",
        "cada semilla guarda una estación",
        "y un secreto despierto en la corteza." } },
    { { "Se alinean estrellas en la mesa,",
        "constelación de nombres y de espejos,",
        "un dedo toca una y todas arden",
        "en el pequeño cielo de la tarde." } }
};

static const Estrofa mareas[] = {
    { { "Algo se suma en el centro del pecho,",
        "algo se pierde cuando cae la tarde,",
        "entre dos aguas cabe el mundo entero",
        "y un resto mínimo de sol." } },
    { { "La mano cuenta y descuenta sus dedos,",
        "el mar reparte espuma entre las rocas,",
        "en el balance exacto de la arena",
        "la vida multiplica sus raíces." } }
};

static const Estrofa voces[] = {
    { { "Una voz cruza el patio de las cosas",
        "y deja abierta una canción,",
        "alguien responde desde el otro lado",
        "con una frase que todavía no existe." } },
    { { "La boca dice y el silencio escucha,",
        "la palabra enciende un farol lejano,",
        "por el hilo del aire sube un canto",
        "que el eco devuelve transformado." } }
};

static const Estrofa cierres[] = {
    { { "Al final queda el aire conmovido,",
        "la forma rota de un antiguo canto,",
        "y una ternura parecida al polvo",
        "que el tiempo deja sobre las ventanas." } },
    { { "Cuando el poema cierra los ojos,",
        "el mundo sigue respirando afuera,",
        "y en la ceniza tibia de la página",
        "queda encendida una pequeña estrella." } },
    { { "Todo regresa al cauce de la sombra,",
        "todo se nombra y vuelve a ser silencio,",
        "y sobre el agua quieta del poema",
        "tiembla una luz que todavía canta." } }
};

static void escribir_estrofa(Buffer *poema, const Estrofa *e) {
    for (int i = 0; i < 4; i++) {
        buffer_agregar(poema, e->lineas[i], strlen(e->lineas[i]));
        buffer_poner(poema, '\n');
    }
    buffer_poner(poema, '\n');
}

int importar_c_a_poema(const unsigned char *datos, size_t largo, Buffer *poema, Diagnostico *d) {
    (void)d;
    Cinta c;
    analizar_c(datos, largo, &c);
    Rasgos r = leer_rasgos(&c);
    free(c.f);
    uint64_t h = fnv64(datos, largo);
    int turno = 0;
    escribir_estrofa(poema, &aperturas[h % 3]);
    if (r.recursivas > 0) escribir_estrofa(poema, &espejos[(h >> 4) & 1]);
    if (r.bucles > 0 && turno < 3) { escribir_estrofa(poema, &ruedas[(h >> 8) & 1]); turno++; }
    if (r.ramas > 0 && turno < 3) { escribir_estrofa(poema, &caminos[(h >> 12) & 1]); turno++; }
    if (r.espacios > 0 && turno < 3) { escribir_estrofa(poema, &jardines[(h >> 16) & 1]); turno++; }
    if (r.cuentas > 0 && turno < 3) { escribir_estrofa(poema, &mareas[(h >> 20) & 1]); turno++; }
    if (r.voces > 0 && turno < 3) { escribir_estrofa(poema, &voces[(h >> 24) & 1]); turno++; }
    if (turno == 0) escribir_estrofa(poema, &voces[(h >> 28) & 1]);
    escribir_estrofa(poema, &cierres[(h >> 32) % 3]);
    return 0;
}
