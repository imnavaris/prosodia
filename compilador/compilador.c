#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>

typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned long long u64;

extern const u8 semilla_inicio[];
extern const u8 semilla_fin[];

enum {
    OP_NADA = 0, OP_NUMERO = 1, OP_LETRA = 2, OP_COPIA = 3, OP_OLVIDA = 4,
    OP_CAMBIA = 5, OP_SUMA = 6, OP_RESTA = 7, OP_MULTIPLICA = 8, OP_DIVIDE = 9,
    OP_MODULO = 10, OP_COMPARA = 11, OP_TRAE = 12, OP_GUARDA = 13,
    OP_SALTA = 14, OP_SALTA_CERO = 15, OP_LLAMA = 16, OP_VUELVE = 17,
    OP_SISTEMA = 18, OP_FIN = 19, OP_GUARDA_NOMBRE = 20, OP_TRAE_NOMBRE = 21,
    OP_TRAE_BYTE = 22, OP_GUARDA_BYTE = 23, OP_SALTA_CERO_ES = 24,
    OP_ESCRIBE_NUM = 25, OP_ESCRIBE_SALTO = 26, OP_LEE_NUM = 27,
    OP_ESCRIBE_CHAR = 28, OP_LEE_SIGNO = 29
};

#define NOMBRES_BASE 0x100000u

static u8 *codigo;
static size_t largo_codigo;
static size_t cap_codigo;
static int modo_ir;

typedef struct {
    char nombre[128];
    u32 largo;
    u32 destino;
    int definida;
} Etiqueta;

typedef struct {
    char nombre[128];
    u32 largo;
    u32 parche;
} Pendiente;

typedef struct {
    char nombre[80];
    u32 largo;
    u32 indice;
} Nombre;

typedef struct {
    char de[80];
    char a[80];
} Alias;

static Etiqueta *etiquetas;
static size_t n_etiquetas, cap_etiquetas;
static Pendiente *pendientes;
static size_t n_pendientes, cap_pendientes;
static Nombre *nombres;
static size_t n_nombres, cap_nombres;
static Alias *alias_tabla;
static size_t n_alias, cap_alias;

static void emitir(u8 b) {
    if (largo_codigo == cap_codigo) {
        cap_codigo = cap_codigo ? cap_codigo * 2 : 1024;
        codigo = realloc(codigo, cap_codigo);
    }
    codigo[largo_codigo++] = b;
}

static void emitir_u32(u32 v) {
    emitir((u8)(v & 255));
    emitir((u8)((v >> 8) & 255));
    emitir((u8)((v >> 16) & 255));
    emitir((u8)((v >> 24) & 255));
}

static void emitir_u64(u64 v) {
    int i;
    for (i = 0; i < 8; i++) emitir((u8)((v >> (8 * i)) & 255));
}

static void emitir_parche(u32 *parche) {
    *parche = (u32)largo_codigo;
    emitir_u32(0);
}

static void ir(const char *fmt, ...) {
    if (!modo_ir) return;
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
}

static void agregar_pendiente(const char *nombre, size_t largo, u32 parche) {
    if (n_pendientes == cap_pendientes) {
        cap_pendientes = cap_pendientes ? cap_pendientes * 2 : 64;
        pendientes = realloc(pendientes, cap_pendientes * sizeof(Pendiente));
    }
    if (largo >= sizeof(pendientes[n_pendientes].nombre)) largo = sizeof(pendientes[n_pendientes].nombre) - 1;
    memcpy(pendientes[n_pendientes].nombre, nombre, largo);
    pendientes[n_pendientes].nombre[largo] = 0;
    pendientes[n_pendientes].largo = (u32)largo;
    pendientes[n_pendientes].parche = parche;
    n_pendientes++;
}

static void definir_etiqueta(const char *nombre, size_t largo) {
    size_t i;
    if (largo >= 128) largo = 127;
    for (i = 0; i < n_etiquetas; i++) {
        if (etiquetas[i].largo == largo && memcmp(etiquetas[i].nombre, nombre, largo) == 0) {
            etiquetas[i].destino = (u32)largo_codigo;
            etiquetas[i].definida = 1;
            return;
        }
    }
    if (n_etiquetas == cap_etiquetas) {
        cap_etiquetas = cap_etiquetas ? cap_etiquetas * 2 : 64;
        etiquetas = realloc(etiquetas, cap_etiquetas * sizeof(Etiqueta));
    }
    memcpy(etiquetas[n_etiquetas].nombre, nombre, largo);
    etiquetas[n_etiquetas].nombre[largo] = 0;
    etiquetas[n_etiquetas].largo = (u32)largo;
    etiquetas[n_etiquetas].destino = (u32)largo_codigo;
    etiquetas[n_etiquetas].definida = 1;
    n_etiquetas++;
}

static int buscar_etiqueta(const char *nombre, size_t largo) {
    size_t i;
    for (i = 0; i < n_etiquetas; i++) {
        if (etiquetas[i].largo == largo && memcmp(etiquetas[i].nombre, nombre, largo) == 0) return (int)i;
    }
    return -1;
}

static void poner_u32(size_t pos, u32 v) {
    codigo[pos] = (u8)(v & 255);
    codigo[pos + 1] = (u8)((v >> 8) & 255);
    codigo[pos + 2] = (u8)((v >> 16) & 255);
    codigo[pos + 3] = (u8)((v >> 24) & 255);
}

static void resolver_pendientes(void) {
    size_t i;
    for (i = 0; i < n_pendientes; i++) {
        int idx = buscar_etiqueta(pendientes[i].nombre, pendientes[i].largo);
        u32 destino = idx >= 0 ? etiquetas[idx].destino : (u32)largo_codigo;
        poner_u32(pendientes[i].parche, destino);
    }
}

static void agregar_alias(const char *de, size_t lde, const char *a, size_t la) {
    size_t i;
    if (lde >= 79) lde = 79;
    if (la >= 79) la = 79;
    for (i = 0; i < n_alias; i++) {
        if (strlen(alias_tabla[i].de) == la && memcmp(alias_tabla[i].de, a, la) == 0) {
            memset(alias_tabla[i].a, 0, sizeof(alias_tabla[i].a));
            memcpy(alias_tabla[i].a, de, lde);
            return;
        }
    }
    if (n_alias == cap_alias) {
        cap_alias = cap_alias ? cap_alias * 2 : 32;
        alias_tabla = realloc(alias_tabla, cap_alias * sizeof(Alias));
    }
    memset(&alias_tabla[n_alias], 0, sizeof(Alias));
    memcpy(alias_tabla[n_alias].de, a, la);
    memcpy(alias_tabla[n_alias].a, de, lde);
    n_alias++;
}

static const char *resolver_alias(const char *nombre, size_t largo) {
    size_t i;
    for (i = 0; i < n_alias; i++) {
        if (strlen(alias_tabla[i].de) == largo && memcmp(alias_tabla[i].de, nombre, largo) == 0)
            return alias_tabla[i].a;
    }
    return NULL;
}

static u32 usar_nombre(const char *nombre, size_t largo) {
    size_t i;
    const char *otro = resolver_alias(nombre, largo);
    if (otro) {
        nombre = otro;
        largo = strlen(otro);
    }
    if (largo >= 80) largo = 79;
    for (i = 0; i < n_nombres; i++) {
        if (nombres[i].largo == largo && memcmp(nombres[i].nombre, nombre, largo) == 0) return nombres[i].indice;
    }
    if (n_nombres == cap_nombres) {
        cap_nombres = cap_nombres ? cap_nombres * 2 : 64;
        nombres = realloc(nombres, cap_nombres * sizeof(Nombre));
    }
    memcpy(nombres[n_nombres].nombre, nombre, largo);
    nombres[n_nombres].nombre[largo] = 0;
    nombres[n_nombres].largo = (u32)largo;
    nombres[n_nombres].indice = (u32)n_nombres;
    return (u32)n_nombres++;
}

static char *recortar(char *s) {
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r' || s[n - 1] == '\n')) s[--n] = 0;
    return s;
}

static int igual(const char *a, const char *b) {
    return strcmp(a, b) == 0;
}

static int empieza(const char *s, const char *pre) {
    return strncmp(s, pre, strlen(pre)) == 0;
}

static int termina_punto(const char *s) {
    size_t n = strlen(s);
    return n > 0 && s[n - 1] == '.';
}

static int extraer_u64(const char *s, size_t n, u64 *v) {
    u64 r = 0;
    size_t i;
    int hay = 0;
    int negativo = 0;
    if (n > 0 && s[0] == '-') {
        negativo = 1;
        s++;
        n--;
    }
    for (i = 0; i < n; i++) {
        if (s[i] < '0' || s[i] > '9') return 0;
        r = r * 10 + (u64)(s[i] - '0');
        hay = 1;
    }
    if (!hay) return 0;
    *v = negativo ? 0 - r : r;
    return 1;
}

static int es_articulo_inicial(const char *s) {
    static const char *arts[] = {"el ", "la ", "los ", "las ", "un ", "una ", "unos ", "unas ",
                                 "El ", "La ", "Los ", "Las ", "Un ", "Una ", "Unos ", "Unas "};
    size_t i;
    for (i = 0; i < sizeof(arts) / sizeof(arts[0]); i++) {
        size_t l = strlen(arts[i]);
        if (strncmp(s, arts[i], l) == 0) return (int)l;
    }
    return 0;
}

static void copiar_nombre(const char *s, size_t n, char *dst) {
    if (n >= 79) n = 79;
    memcpy(dst, s, n);
    dst[n] = 0;
    recortar(dst);
    int l;
    while ((l = es_articulo_inicial(dst)) > 0) memmove(dst, dst + l, strlen(dst + l) + 1);
}

static void expandir_contracciones(const char *in, char *out, size_t max) {
    size_t i = 0, j = 0;
    while (in[i] && j + 8 < max) {
        if (strncmp(in + i, " del ", 5) == 0) {
            memcpy(out + j, " de el ", 7);
            j += 7;
            i += 5;
        } else if (strncmp(in + i, " al ", 4) == 0) {
            memcpy(out + j, " a el ", 6);
            j += 6;
            i += 4;
        } else {
            out[j++] = in[i++];
        }
    }
    out[j] = 0;
}

static void procesar_linea(const char *linea_original);

static void compilar_clausula(char *s) {
    s = recortar(s);
    size_t n = strlen(s);
    if (n == 0) return;
    if (s[n - 1] != '.') {
        s[n] = '.';
        s[n + 1] = 0;
    }
    procesar_linea(s);
}

static int partir_por(char *s, const char *sep, char *izq, char *der) {
    char *p = strstr(s, sep);
    if (!p) return 0;
    size_t li = (size_t)(p - s);
    size_t ld = strlen(p + strlen(sep));
    memcpy(izq, s, li);
    izq[li] = 0;
    memcpy(der, p + strlen(sep), ld + 1);
    return 1;
}

static void procesar_linea(const char *linea_original) {
    char linea[1024];
    char expandida[1024];
    expandir_contracciones(linea_original, expandida, sizeof(expandida));
    strncpy(linea, expandida, sizeof(linea) - 1);
    linea[sizeof(linea) - 1] = 0;
    char *s = recortar(linea);
    while ((s[0] == ' ') || (s[0] == '\xC2' && (s[1] == '\xA1' || s[1] == '\xBF'))) s += (s[0] == ' ') ? 1 : 2;
    if (*s == 0) return;
    {
        size_t nl = strlen(s);
        int diferido = 0;
        while (nl > 0 && (s[nl - 1] == ' ' || s[nl - 1] == '\t')) s[--nl] = 0;
        if (nl >= 3 && strcmp(s + nl - 3, "...") == 0) {
            s[nl - 3] = 0;
            s = recortar(s);
            diferido = 1;
        } else {
            if (nl > 0 && (s[nl - 1] == '!' || s[nl - 1] == '?' || s[nl - 1] == ',' || s[nl - 1] == ';'))
                s[nl - 1] = '.';
            nl = strlen(s);
            if (nl > 0 && s[nl - 1] != '.' && nl + 2 < sizeof(linea)) {
                s[nl] = '.';
                s[nl + 1] = 0;
            }
        }
        if (diferido) {
            ir("DIFERIDO %s\n", s);
            emitir(OP_NADA);
            return;
        }
    }

    if (igual(s, "Nace la nada.")) { ir("NACE 0\n"); emitir(OP_NADA); return; }
    if (igual(s, "Aúno.") || igual(s, "Reúno.") || igual(s, "Sumo.")) { ir("SUMA\n"); emitir(OP_SUMA); return; }
    if (igual(s, "Sustraigo.") || igual(s, "Despojo.") || igual(s, "Resto.")) { ir("RESTA\n"); emitir(OP_RESTA); return; }
    if (igual(s, "Fecundo.") || igual(s, "Propago.") || igual(s, "Multiplico.")) { ir("MULTIPLICA\n"); emitir(OP_MULTIPLICA); return; }
    if (igual(s, "Parto.") || igual(s, "Reparto.") || igual(s, "Divido.")) { ir("DIVIDE\n"); emitir(OP_DIVIDE); return; }
    if (igual(s, "Recojo el resto.") || igual(s, "Módulo.")) { ir("MODULO\n"); emitir(OP_MODULO); return; }
    if (igual(s, "Sopeso.") || igual(s, "Equilibro.") || igual(s, "Comparo.")) { ir("COMPARA\n"); emitir(OP_COMPARA); return; }
    if (igual(s, "Escucho una cifra.") || igual(s, "Leo un número.")) { ir("ENTRADA NÚMERO\n"); emitir(OP_LEE_NUM); return; }
    if (igual(s, "Descifro un signo.") || igual(s, "Leo un signo.")) { ir("ENTRADA SIGNO\n"); emitir(OP_LEE_SIGNO); return; }
    if (igual(s, "Proclamo la cifra.") || igual(s, "Escribe el número.")) { ir("SALIDA NÚMERO\n"); emitir(OP_ESCRIBE_NUM); return; }
    if (igual(s, "Trazo un silencio.") || igual(s, "Escribe el salto.")) { ir("SALIDA SALTO\n"); emitir(OP_ESCRIBE_SALTO); return; }
    if (igual(s, "Dejo una letra.") || igual(s, "Escribe la letra.")) { ir("SALIDA LETRA\n"); emitir(OP_ESCRIBE_CHAR); return; }
    if (igual(s, "Vuelvo al silencio.") || igual(s, "Vuelvo a el silencio.") || igual(s, "Vuelvo.")) { ir("VUELVE\n"); emitir(OP_VUELVE); return; }
    if (empieza(s, "Evoco ") && termina_punto(s)) {
        char nombre[80];
        const char *pre = "Evoco ";
        size_t n = strlen(s) - strlen(pre) - 1;
        copiar_nombre(s + strlen(pre), n, nombre);
        ir("TRAE %s\n", nombre);
        emitir(OP_TRAE_NOMBRE);
        emitir_u32(usar_nombre(nombre, strlen(nombre)));
        return;
    }
    if (empieza(s, "Deposito en ") && termina_punto(s)) {
        char nombre[80];
        const char *pre = "Deposito en ";
        size_t n = strlen(s) - strlen(pre) - 1;
        copiar_nombre(s + strlen(pre), n, nombre);
        ir("GUARDA %s\n", nombre);
        emitir(OP_GUARDA_NOMBRE);
        emitir_u32(usar_nombre(nombre, strlen(nombre)));
        return;
    }
    if (empieza(s, "Aquí nace ") && termina_punto(s)) {
        char nombre[128];
        const char *pre = "Aquí nace ";
        size_t n = strlen(s) - strlen(pre) - 1;
        copiar_nombre(s + strlen(pre), n, nombre);
        ir("ETIQUETA %s\n", nombre);
        definir_etiqueta(nombre, strlen(nombre));
        return;
    }
    if (empieza(s, "Que el canto vuele a ") && termina_punto(s)) {
        char nombre[128];
        u32 parche;
        const char *pre = "Que el canto vuele a ";
        size_t n = strlen(s) - strlen(pre) - 1;
        copiar_nombre(s + strlen(pre), n, nombre);
        ir("SALTA %s\n", nombre);
        emitir(OP_SALTA);
        emitir_parche(&parche);
        agregar_pendiente(nombre, strlen(nombre), parche);
        return;
    }
    if (empieza(s, "Si el aliento es silencio, que el canto vuele a ") && termina_punto(s)) {
        char nombre[128];
        u32 parche;
        const char *pre = "Si el aliento es silencio, que el canto vuele a ";
        size_t n = strlen(s) - strlen(pre) - 1;
        copiar_nombre(s + strlen(pre), n, nombre);
        ir("SALTA_SI_CERO %s\n", nombre);
        emitir(OP_SALTA_CERO_ES);
        emitir_parche(&parche);
        agregar_pendiente(nombre, strlen(nombre), parche);
        return;
    }
    if (empieza(s, "Si el aliento no es silencio, que el canto vuele a ") && termina_punto(s)) {
        char nombre[128];
        u32 parche;
        const char *pre = "Si el aliento no es silencio, que el canto vuele a ";
        size_t n = strlen(s) - strlen(pre) - 1;
        copiar_nombre(s + strlen(pre), n, nombre);
        ir("SALTA_SI_NO_CERO %s\n", nombre);
        emitir(OP_SALTA_CERO);
        emitir_parche(&parche);
        agregar_pendiente(nombre, strlen(nombre), parche);
        return;
    }
    if (empieza(s, "Que el canto llame a ") && termina_punto(s)) {
        char nombre[128];
        u32 parche;
        const char *pre = "Que el canto llame a ";
        size_t n = strlen(s) - strlen(pre) - 1;
        copiar_nombre(s + strlen(pre), n, nombre);
        ir("LLAMA %s\n", nombre);
        emitir(OP_LLAMA);
        emitir_parche(&parche);
        agregar_pendiente(nombre, strlen(nombre), parche);
        return;
    }
    if (empieza(s, "Nace el número ") && termina_punto(s)) {
        u64 v;
        size_t n = strlen(s) - (sizeof("Nace el número ") - 1) - 1;
        if (extraer_u64(s + sizeof("Nace el número ") - 1, n, &v)) {
            ir("NACE %llu\n", v);
            emitir(OP_NUMERO);
            emitir_u64(v);
            return;
        }
    }
    if (empieza(s, "Nace la letra ") && termina_punto(s) && strlen(s) > sizeof("Nace la letra ")) {
        u8 c = (u8)s[sizeof("Nace la letra ") - 1];
        ir("NACE_LETRA %u\n", (unsigned)c);
        emitir(OP_LETRA);
        emitir(c);
        return;
    }
    if (igual(s, "Copio la cima.")) { ir("COPIA\n"); emitir(OP_COPIA); return; }
    if (igual(s, "Olvido la cima.")) { ir("OLVIDA\n"); emitir(OP_OLVIDA); return; }
    if (igual(s, "Cambio la cima.")) { ir("CAMBIA\n"); emitir(OP_CAMBIA); return; }
    if (igual(s, "Sumo.")) { ir("SUMA\n"); emitir(OP_SUMA); return; }
    if (igual(s, "Resto.")) { ir("RESTA\n"); emitir(OP_RESTA); return; }
    if (igual(s, "Multiplico.")) { ir("MULTIPLICA\n"); emitir(OP_MULTIPLICA); return; }
    if (igual(s, "Divido.")) { ir("DIVIDE\n"); emitir(OP_DIVIDE); return; }
    if (igual(s, "Módulo.")) { ir("MODULO\n"); emitir(OP_MODULO); return; }
    if (igual(s, "Comparo.")) { ir("COMPARA\n"); emitir(OP_COMPARA); return; }
    if (igual(s, "Traigo de la memoria.")) { ir("TRAE_MEMORIA\n"); emitir(OP_TRAE); return; }
    if (igual(s, "Guardo en la memoria.")) { ir("GUARDA_MEMORIA\n"); emitir(OP_GUARDA); return; }
    if (igual(s, "Traigo el octeto.")) { ir("TRAE_OCTETO\n"); emitir(OP_TRAE_BYTE); return; }
    if (igual(s, "Guardo el octeto.")) { ir("GUARDA_OCTETO\n"); emitir(OP_GUARDA_BYTE); return; }
    if (igual(s, "Escribe el número.")) { ir("SALIDA NÚMERO\n"); emitir(OP_ESCRIBE_NUM); return; }
    if (igual(s, "Escribe el salto.")) { ir("SALIDA SALTO\n"); emitir(OP_ESCRIBE_SALTO); return; }
    if (igual(s, "Escribe la letra.")) { ir("SALIDA LETRA\n"); emitir(OP_ESCRIBE_CHAR); return; }
    if (igual(s, "Leo un número.")) { ir("ENTRADA NÚMERO\n"); emitir(OP_LEE_NUM); return; }
    if (igual(s, "Leo un signo.")) { ir("ENTRADA SIGNO\n"); emitir(OP_LEE_SIGNO); return; }
    if (igual(s, "Vuelvo.")) { ir("VUELVE\n"); emitir(OP_VUELVE); return; }
    if (igual(s, "Fin.")) { ir("FIN\n"); emitir(OP_FIN); return; }

    if (empieza(s, "Etiqueta ") && termina_punto(s)) {
        char nombre[128];
        size_t n = strlen(s) - (sizeof("Etiqueta ") - 1) - 1;
        copiar_nombre(s + sizeof("Etiqueta ") - 1, n, nombre);
        ir("ETIQUETA %s\n", nombre);
        definir_etiqueta(nombre, strlen(nombre));
        return;
    }
    if (empieza(s, "Salto a ") && termina_punto(s)) {
        char nombre[128];
        u32 parche;
        size_t n = strlen(s) - (sizeof("Salto a ") - 1) - 1;
        copiar_nombre(s + sizeof("Salto a ") - 1, n, nombre);
        ir("SALTA %s\n", nombre);
        emitir(OP_SALTA);
        emitir_parche(&parche);
        agregar_pendiente(nombre, strlen(nombre), parche);
        return;
    }
    if (empieza(s, "Si la cima no es cero, salto a ") && termina_punto(s)) {
        char nombre[128];
        u32 parche;
        const char *pre = "Si la cima no es cero, salto a ";
        size_t n = strlen(s) - strlen(pre) - 1;
        copiar_nombre(s + strlen(pre), n, nombre);
        ir("SALTA_SI_NO_CERO %s\n", nombre);
        emitir(OP_SALTA_CERO);
        emitir_parche(&parche);
        agregar_pendiente(nombre, strlen(nombre), parche);
        return;
    }
    if (empieza(s, "Si la cima es cero, salto a ") && termina_punto(s)) {
        char nombre[128];
        u32 parche;
        const char *pre = "Si la cima es cero, salto a ";
        size_t n = strlen(s) - strlen(pre) - 1;
        copiar_nombre(s + strlen(pre), n, nombre);
        ir("SALTA_SI_CERO %s\n", nombre);
        emitir(OP_SALTA_CERO_ES);
        emitir_parche(&parche);
        agregar_pendiente(nombre, strlen(nombre), parche);
        return;
    }
    if (empieza(s, "Marco llamada a ") && termina_punto(s)) {
        char nombre[128];
        u32 parche;
        const char *pre = "Marco llamada a ";
        size_t n = strlen(s) - strlen(pre) - 1;
        copiar_nombre(s + strlen(pre), n, nombre);
        ir("LLAMA %s\n", nombre);
        emitir(OP_LLAMA);
        emitir_parche(&parche);
        agregar_pendiente(nombre, strlen(nombre), parche);
        return;
    }
    if (empieza(s, "Llamo a ") && termina_punto(s)) {
        char nombre[128];
        u32 parche;
        const char *pre = "Llamo a ";
        size_t n = strlen(s) - strlen(pre) - 1;
        copiar_nombre(s + strlen(pre), n, nombre);
        ir("LLAMA %s\n", nombre);
        emitir(OP_LLAMA);
        emitir_parche(&parche);
        agregar_pendiente(nombre, strlen(nombre), parche);
        return;
    }
    if (empieza(s, "Invoco ") && termina_punto(s)) {
        char nombre[128];
        const char *pre = "Invoco ";
        size_t n = strlen(s) - strlen(pre) - 1;
        copiar_nombre(s + strlen(pre), n, nombre);
        ir("INVOCA %s\n", nombre);
        emitir(OP_NADA);
        return;
    }
    if (empieza(s, "Digo ") && termina_punto(s)) {
        size_t n = strlen(s) - (sizeof("Digo ") - 1) - 1;
        char texto[128];
        copiar_nombre(s + sizeof("Digo ") - 1, n, texto);
        ir("DECIR %s\n", texto);
        emitir(OP_NADA);
        return;
    }
    if ((empieza(s, "Pido al sistema ") || empieza(s, "Pido a el sistema ")) && termina_punto(s)) {
        u64 v;
        const char *pre = empieza(s, "Pido a el sistema ") ? "Pido a el sistema " : "Pido al sistema ";
        size_t n = strlen(s) - strlen(pre) - 1;
        if (extraer_u64(s + strlen(pre), n, &v)) {
            ir("SISTEMA %llu\n", v);
            emitir(OP_SISTEMA);
            emitir((u8)v);
            return;
        }
    }
    if (empieza(s, "Guardo en ") && termina_punto(s)) {
        char nombre[80];
        const char *pre = "Guardo en ";
        size_t n = strlen(s) - strlen(pre) - 1;
        copiar_nombre(s + strlen(pre), n, nombre);
        ir("GUARDA %s\n", nombre);
        emitir(OP_GUARDA_NOMBRE);
        emitir_u32(usar_nombre(nombre, strlen(nombre)));
        return;
    }
    if (empieza(s, "Traigo de ") && termina_punto(s)) {
        char nombre[80];
        const char *pre = "Traigo de ";
        size_t n = strlen(s) - strlen(pre) - 1;
        copiar_nombre(s + strlen(pre), n, nombre);
        ir("TRAE %s\n", nombre);
        emitir(OP_TRAE_NOMBRE);
        emitir_u32(usar_nombre(nombre, strlen(nombre)));
        return;
    }
    if (empieza(s, "Creo un número ") && termina_punto(s)) {
        u64 v;
        const char *pre = "Creo un número ";
        size_t n = strlen(s) - strlen(pre) - 1;
        if (extraer_u64(s + strlen(pre), n, &v)) {
            ir("NACE_PROPIO %llu\n", v);
            emitir(OP_NUMERO);
            emitir_u64(v);
            return;
        }
    }
    if (empieza(s, "Creas un número ") && termina_punto(s)) {
        u64 v;
        const char *pre = "Creas un número ";
        size_t n = strlen(s) - strlen(pre) - 1;
        if (extraer_u64(s + strlen(pre), n, &v)) {
            ir("NACE_ENTORNO %llu\n", v);
            emitir(OP_NUMERO);
            emitir_u64(v);
            return;
        }
    }
    if (empieza(s, "Crea un número ") && termina_punto(s)) {
        u64 v;
        const char *pre = "Crea un número ";
        size_t n = strlen(s) - strlen(pre) - 1;
        if (extraer_u64(s + strlen(pre), n, &v)) {
            ir("NACE_MUNDO %llu\n", v);
            emitir(OP_NUMERO);
            emitir_u64(v);
            return;
        }
    }
    if (empieza(s, "Creo ") && termina_punto(s)) {
        char nombre[80];
        const char *pre = "Creo ";
        size_t n = strlen(s) - strlen(pre) - 1;
        copiar_nombre(s + strlen(pre), n, nombre);
        ir("NACE %s\n", nombre);
        emitir(OP_NADA);
        emitir(OP_GUARDA_NOMBRE);
        emitir_u32(usar_nombre(nombre, strlen(nombre)));
        return;
    }
    if (igual(s, "Sumas.")) { ir("SUMA_ENTORNO\n"); emitir(OP_SUMA); return; }
    if (igual(s, "Suma.")) { ir("SUMA_MUNDO\n"); emitir(OP_SUMA); return; }
    if (igual(s, "Sumé.")) { ir("SUMA_GUARDADA\n"); emitir(OP_SUMA); return; }
    if (igual(s, "Sumaré.")) { ir("SUMA_DIFERIDA\n"); emitir(OP_SUMA); return; }
    if (igual(s, "Sume.")) { ir("SUMA_DEFINIDA\n"); emitir(OP_SUMA); return; }
    if (igual(s, "Sumá.")) { ir("SUMA_EFECTO\n"); emitir(OP_SUMA); return; }
    if (igual(s, "sumo.")) { ir("SUMA\n"); emitir(OP_SUMA); return; }
    if (igual(s, "resto.")) { ir("RESTA\n"); emitir(OP_RESTA); return; }
    if (igual(s, "multiplico.")) { ir("MULTIPLICA\n"); emitir(OP_MULTIPLICA); return; }
    if (igual(s, "divido.")) { ir("DIVIDE\n"); emitir(OP_DIVIDE); return; }
    if (igual(s, "módulo.")) { ir("MODULO\n"); emitir(OP_MODULO); return; }
    if (igual(s, "comparo.")) { ir("COMPARA\n"); emitir(OP_COMPARA); return; }

    if (empieza(s, "Aunque la cima sea cero, salto a ") && termina_punto(s)) {
        char nombre[128];
        u32 parche;
        const char *pre = "Aunque la cima sea cero, salto a ";
        size_t n = strlen(s) - strlen(pre) - 1;
        copiar_nombre(s + strlen(pre), n, nombre);
        ir("AUNQUE_SALTA_CERO %s\n", nombre);
        emitir(OP_SALTA_CERO_ES);
        emitir_parche(&parche);
        agregar_pendiente(nombre, strlen(nombre), parche);
        return;
    }
    if (empieza(s, "Aunque ") && termina_punto(s)) {
        ir("AUNQUE %s\n", s);
        emitir(OP_NADA);
        return;
    }

    if (strstr(s, " o sea ")) {
        char izq[512], der[512];
        if (partir_por(s, " o sea ", izq, der)) {
            char nom_izq[80], nom_der[80];
            size_t li, ld;
            char *ti = recortar(izq);
            char *td = recortar(der);
            size_t ni = strlen(ti), nd = strlen(td);
            if (ni > 0 && ti[ni - 1] == '.') ti[--ni] = 0;
            if (nd > 0 && td[nd - 1] == '.') td[--nd] = 0;
            copiar_nombre(ti, ni, nom_izq);
            copiar_nombre(td, nd, nom_der);
            li = strlen(nom_izq);
            ld = strlen(nom_der);
            if (li > 0 && ld > 0) {
                usar_nombre(nom_izq, li);
                usar_nombre(nom_der, ld);
                agregar_alias(nom_izq, li, nom_der, ld);
                ir("ALIAS %s %s\n", nom_izq, nom_der);
            } else {
                ir("ALIAS NULO NULO\n");
            }
            emitir(OP_NADA);
            return;
        }
    }
    if (strstr(s, "; ") && termina_punto(s)) {
        char izq[512], der[512];
        if (partir_por(s, "; ", izq, der)) {
            compilar_clausula(izq);
            compilar_clausula(der);
            return;
        }
    }
    if (strstr(s, " y ") && termina_punto(s)) {
        char izq[512], der[512];
        if (partir_por(s, " y ", izq, der)) {
            compilar_clausula(izq);
            compilar_clausula(der);
            return;
        }
    }
    if (strstr(s, " pero ") && termina_punto(s)) {
        char izq[512], der[512];
        if (partir_por(s, " pero ", izq, der)) {
            ir("PERO %s | %s\n", recortar(izq), recortar(der));
            compilar_clausula(izq);
            compilar_clausula(der);
            return;
        }
    }
    if (strstr(s, " o ") && termina_punto(s)) {
        char izq[512], der[512];
        if (partir_por(s, " o ", izq, der)) {
            ir("O %s | %s\n", recortar(izq), recortar(der));
            compilar_clausula(izq);
            return;
        }
    }

    ir("NOMINAL %s\n", s);
    emitir(OP_NADA);
}

static void reiniciar_compilador(void) {
    free(codigo); codigo = NULL; largo_codigo = 0; cap_codigo = 0;
    free(etiquetas); etiquetas = NULL; n_etiquetas = 0; cap_etiquetas = 0;
    free(pendientes); pendientes = NULL; n_pendientes = 0; cap_pendientes = 0;
    free(nombres); nombres = NULL; n_nombres = 0; cap_nombres = 0;
    free(alias_tabla); alias_tabla = NULL; n_alias = 0; cap_alias = 0;
}

static u8 *leer_archivo(const char *ruta, size_t *largo) {
    FILE *f = fopen(ruta, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return NULL; }
    u8 *buf = malloc((size_t)n + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t leido = fread(buf, 1, (size_t)n, f);
    fclose(f);
    buf[leido] = 0;
    *largo = leido;
    return buf;
}

static void compilar_fuente(const u8 *texto, size_t largo) {
    size_t i = 0;
    while (i < largo) {
        size_t ini = i;
        while (i < largo && texto[i] != '\n') i++;
        size_t fin = i;
        if (i < largo) i++;
        char linea[1024];
        size_t n = fin - ini;
        if (n >= sizeof(linea)) n = sizeof(linea) - 1;
        memcpy(linea, texto + ini, n);
        linea[n] = 0;
        procesar_linea(linea);
    }
    resolver_pendientes();
}

static int compilar_a_archivo(const char *entrada, const char *salida) {
    size_t largo;
    u8 *texto = leer_archivo(entrada, &largo);
    if (!texto) {
        fprintf(stderr, "No se pudo leer %s\n", entrada);
        return 1;
    }
    reiniciar_compilador();
    modo_ir = 0;
    compilar_fuente(texto, largo);
    free(texto);
    size_t tam_semilla = (size_t)(semilla_fin - semilla_inicio);
    size_t total = tam_semilla + largo_codigo + 13;
    u8 *salida_buf = malloc(total);
    if (!salida_buf) return 1;
    memcpy(salida_buf, semilla_inicio, tam_semilla);
    memcpy(salida_buf + tam_semilla, codigo, largo_codigo);
    u64 l = (u64)largo_codigo;
    for (int k = 0; k < 8; k++) salida_buf[tam_semilla + largo_codigo + k] = (u8)((l >> (8 * k)) & 255);
    memcpy(salida_buf + tam_semilla + largo_codigo + 8, "PRSB1", 5);
    FILE *f = fopen(salida, "wb");
    if (!f) {
        fprintf(stderr, "No se pudo escribir %s\n", salida);
        free(salida_buf);
        return 1;
    }
    fwrite(salida_buf, 1, total, f);
    fclose(f);
    chmod(salida, 0755);
    free(salida_buf);
    return 0;
}

static u64 fnv1a(const u8 *s, size_t n) {
    u64 h = 1469598103934665603ULL;
    size_t i;
    for (i = 0; i < n; i++) {
        h ^= (u64)s[i];
        h *= 1099511628211ULL;
    }
    return h;
}

typedef struct {
    char forma[128];
    char categoria[64];
} EntradaLex;

static EntradaLex *lex;
static size_t n_lex, cap_lex;

static void cargar_lexico(const char *ruta) {
    FILE *f = fopen(ruta, "r");
    if (!f) return;
    char linea[512];
    while (fgets(linea, sizeof(linea), f)) {
        char *p = linea;
        char *tab = strchr(p, '\t');
        if (!tab) continue;
        *tab = 0;
        char *cat = tab + 1;
        char *tab2 = strchr(cat, '\t');
        if (tab2) *tab2 = 0;
        size_t i;
        for (i = 0; i < n_lex; i++) {
            if (strcmp(lex[i].forma, p) == 0) {
                strncpy(lex[i].categoria, cat, sizeof(lex[i].categoria) - 1);
                lex[i].categoria[sizeof(lex[i].categoria) - 1] = 0;
                goto siguiente;
            }
        }
        if (n_lex == cap_lex) {
            cap_lex = cap_lex ? cap_lex * 2 : 256;
            lex = realloc(lex, cap_lex * sizeof(EntradaLex));
        }
        memset(&lex[n_lex], 0, sizeof(EntradaLex));
        {
            size_t lp = strlen(p);
            if (lp >= sizeof(lex[n_lex].forma)) lp = sizeof(lex[n_lex].forma) - 1;
            memcpy(lex[n_lex].forma, p, lp);
            size_t lc = strlen(cat);
            if (lc >= sizeof(lex[n_lex].categoria)) lc = sizeof(lex[n_lex].categoria) - 1;
            memcpy(lex[n_lex].categoria, cat, lc);
        }
        char *nl = strchr(lex[n_lex].forma, '\n');
        if (nl) *nl = 0;
        char *cr = strchr(lex[n_lex].forma, '\r');
        if (cr) *cr = 0;
        n_lex++;
    siguiente:;
    }
    fclose(f);
}

static const char *categoria_lex(const char *forma) {
    size_t i;
    for (i = 0; i < n_lex; i++) if (strcmp(lex[i].forma, forma) == 0) return lex[i].categoria;
    return NULL;
}

static int signo(u8 c) {
    return c == '.' || c == ',' || c == ';' || c == ':' || c == '!' || c == '?' || c == '(' || c == ')' || c == '"';
}

static void analizar_ast(const u8 *texto, size_t largo) {
    if (largo == 0) {
        printf("PROGRAMA 0 0\n");
        return;
    }
    typedef struct {
        size_t ini, fin;
        char tipo[32];
        char forma[128];
    } Token;
    Token *toks = NULL;
    size_t n = 0, cap = 0;
    size_t i = 0;
    while (i < largo) {
        while (i < largo && (texto[i] == ' ' || texto[i] == '\t' || texto[i] == '\r' || texto[i] == '\n')) i++;
        if (i >= largo) break;
        size_t ini = i;
        if (signo(texto[i])) {
            i++;
            if (n == cap) { cap = cap ? cap * 2 : 64; toks = realloc(toks, cap * sizeof(Token)); }
            toks[n].ini = ini; toks[n].fin = i;
            strcpy(toks[n].tipo, "SIGNO");
            toks[n].forma[0] = (char)texto[ini];
            toks[n].forma[1] = 0;
            n++;
            continue;
        }
        while (i < largo && !(texto[i] == ' ' || texto[i] == '\t' || texto[i] == '\r' || texto[i] == '\n') && !signo(texto[i])) i++;
        size_t m = i - ini;
        if (m > 127) m = 127;
        if (n == cap) { cap = cap ? cap * 2 : 64; toks = realloc(toks, cap * sizeof(Token)); }
        toks[n].ini = ini; toks[n].fin = i;
        memcpy(toks[n].forma, texto + ini, m);
        toks[n].forma[m] = 0;
        toks[n].tipo[0] = 0;
        n++;
    }
    size_t k = 0;
    while (k < n) {
        Token *t = &toks[k];
        if (strcmp(t->tipo, "SIGNO") == 0) {
            k++;
            continue;
        }
        if (strcmp(t->forma, "o") == 0 && k + 1 < n && strcmp(toks[k + 1].forma, "sea") == 0) {
            strcpy(t->tipo, "CONECTOR");
            t->fin = toks[k + 1].fin;
            strcpy(t->forma, "o sea");
            strcpy(toks[k + 1].tipo, "OMITIR");
            k += 2;
            continue;
        }
        if (strcmp(t->forma, "y") == 0 || strcmp(t->forma, "o") == 0 || strcmp(t->forma, "pero") == 0 || strcmp(t->forma, "aunque") == 0) {
            strcpy(t->tipo, "CONECTOR");
        } else {
            int numero = strlen(t->forma) > 0;
            for (size_t j = 0; j < strlen(t->forma); j++) if (t->forma[j] < '0' || t->forma[j] > '9') numero = 0;
            if (numero) {
                strcpy(t->tipo, "NÚMERO");
            } else {
                const char *cat = categoria_lex(t->forma);
                if (cat) {
                    if (strcmp(cat, "sustantivo") == 0) strcpy(t->tipo, "SUSTANTIVO");
                    else if (strcmp(cat, "verbo") == 0) strcpy(t->tipo, "VERBO");
                    else if (strcmp(cat, "adjetivo") == 0) strcpy(t->tipo, "ADJETIVO");
                    else if (strcmp(cat, "adverbio") == 0) strcpy(t->tipo, "ADVERBIO");
                    else if (strcmp(cat, "pronombre") == 0) strcpy(t->tipo, "PRONOMBRE");
                    else if (strcmp(cat, "determinante") == 0) strcpy(t->tipo, "DETERMINANTE");
                    else if (strcmp(cat, "conector") == 0) strcpy(t->tipo, "CONECTOR");
                    else strcpy(t->tipo, "NOMINAL");
                } else {
                    strcpy(t->tipo, "NOMINAL");
                }
            }
        }
        k++;
    }
    size_t visibles = 0;
    for (k = 0; k < n; k++) if (strcmp(toks[k].tipo, "OMITIR") != 0) visibles++;
    printf("NODO PROGRAMA 0 %zu %zu\n", largo, visibles);
    for (k = 0; k < n; k++) {
        if (strcmp(toks[k].tipo, "OMITIR") == 0) continue;
        if (strcmp(toks[k].tipo, "NOMINAL") == 0) {
            u64 id = fnv1a((const u8 *)toks[k].forma, strlen(toks[k].forma));
            printf("NODO NOMINAL %zu %zu id=%016llx\n", toks[k].ini, toks[k].fin, (unsigned long long)id);
        } else {
            printf("NODO %s %zu %zu 0\n", toks[k].tipo, toks[k].ini, toks[k].fin);
        }
    }
    free(toks);
}

static int ejecutar_programa(const char *entrada) {
    char tmp[128];
    snprintf(tmp, sizeof(tmp), "/tmp/prosodia-ejec-%ld", (long)getpid());
    if (compilar_a_archivo(entrada, tmp) != 0) return 1;
    execl(tmp, tmp, (char *)NULL);
    perror("ejecutar");
    return 127;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Uso: prosodia <compilar|ejecutar|analizar|version>\n");
        return 1;
    }
    if (strcmp(argv[1], "version") == 0) {
        printf("Prosodia 0.1\n");
        return 0;
    }
    if (strcmp(argv[1], "compilar") == 0) {
        if (argc < 4) { fprintf(stderr, "Falta entrada o salida\n"); return 1; }
        const char *entrada = NULL;
        const char *salida = NULL;
        for (int i = 2; i < argc; i++) {
            if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) { salida = argv[++i]; }
            else if (!entrada) entrada = argv[i];
        }
        if (!entrada || !salida) { fprintf(stderr, "Falta entrada o salida\n"); return 1; }
        return compilar_a_archivo(entrada, salida);
    }
    if (strcmp(argv[1], "ejecutar") == 0) {
        if (argc < 3) { fprintf(stderr, "Falta entrada\n"); return 1; }
        return ejecutar_programa(argv[2]);
    }
    if (strcmp(argv[1], "analizar") == 0) {
        int irflag = 0;
        const char *archivo = NULL;
        const char *lexicos[64];
        size_t nlex = 0;
        for (int i = 2; i < argc; i++) {
            if (strcmp(argv[i], "--ir") == 0) irflag = 1;
            else if (strcmp(argv[i], "--lexico") == 0 && i + 1 < argc) {
                if (nlex < 64) lexicos[nlex++] = argv[++i];
            } else if (!archivo) archivo = argv[i];
        }
        if (!archivo) { fprintf(stderr, "Falta archivo\n"); return 1; }
        cargar_lexico("lengua/base.tsv");
        for (size_t j = 0; j < nlex; j++) cargar_lexico(lexicos[j]);
        size_t largo;
        u8 *texto = leer_archivo(archivo, &largo);
        if (!texto) { fprintf(stderr, "No se pudo leer %s\n", archivo); return 1; }
        if (irflag) {
            reiniciar_compilador();
            modo_ir = 1;
            compilar_fuente(texto, largo);
        } else {
            analizar_ast(texto, largo);
        }
        free(texto);
        return 0;
    }
    fprintf(stderr, "Orden desconocida: %s\n", argv[1]);
    return 1;
}
