typedef unsigned long u64;
typedef long i64;
typedef unsigned char u8;
typedef unsigned int u32;

#define MAX_CODIGO (256 * 1024)
#define MAX_MEMORIA (16 * 1024 * 1024)
#define MAX_PILA (1024 * 1024)
#define MAX_LINEAS 20000
#define MAX_ETIQUETAS 512
#define MAX_NOMBRE 128

enum {
    OP_NADA = 0,
    OP_NUMERO = 1,
    OP_LETRA = 2,
    OP_COPIA = 3,
    OP_OLVIDA = 4,
    OP_CAMBIA = 5,
    OP_SUMA = 6,
    OP_RESTA = 7,
    OP_MULTIPLICA = 8,
    OP_DIVIDE = 9,
    OP_MODULO = 10,
    OP_COMPARA = 11,
    OP_TRAE = 12,
    OP_GUARDA = 13,
    OP_SALTA = 14,
    OP_SALTA_CERO = 15,
    OP_LLAMA = 16,
    OP_VUELVE = 17,
    OP_SISTEMA = 18,
    OP_FIN = 19,
    OP_GUARDA_NOMBRE = 20,
    OP_TRAE_NOMBRE = 21,
    OP_TRAE_BYTE = 22,
    OP_GUARDA_BYTE = 23,
    OP_SALTA_CERO_ES = 24,
    OP_ESCRIBE_NUM = 25,
    OP_ESCRIBE_SALTO = 26,
    OP_LEE_NUM = 27,
    OP_ESCRIBE_CHAR = 28,
    OP_LEE_SIGNO = 29,
    OP_TEXTO = 30,
    OP_VOCES = 31,
    OP_LARGO_VOZ = 32,
    OP_PREFIJO = 33,
    OP_TROZO = 34,
    OP_NUMERO_VOZ = 35,
    OP_TOMO_VERSO = 36,
    OP_TABLA_NUEVA = 37,
    OP_TABLA_GUARDA = 38,
    OP_TABLA_TRAE = 39,
    OP_LISTA_NUEVA = 40,
    OP_LISTA_ANADE = 41,
    OP_LISTA_CUENTA = 42,
    OP_LISTA_TRAE = 43,
    OP_LEE_VOZ = 44
};

#define ARENA_BASE 0x200000u
#define ARENA_TOPE 0x7E0000u

#define NOMBRES_BASE 0x100000u
#define MAX_NOMBRES 4096
#define MAX_NOMBRE_NOM 64

typedef struct {
    u8 nombre[MAX_NOMBRE_NOM];
    u32 largo;
    u64 direccion;
} Nombre;

static Nombre nombres[MAX_NOMBRES];
static u32 n_nombres;

static u8 codigo[MAX_CODIGO];
static u32 largo_codigo;
static u64 memoria[MAX_MEMORIA / 8];
static u64 pila[MAX_PILA];
static u8 archivo_propio[1024 * 1024];
static u8 entrada[512 * 1024];
static u8 salida[1024 * 1024 + 64];

typedef struct {
    u8 nombre[MAX_NOMBRE];
    u32 largo;
    u32 destino;
    u32 parche;
} Etiqueta;

static Etiqueta etiquetas[MAX_ETIQUETAS];
static u32 n_etiquetas;

static i64 sys3(i64 n, i64 a, i64 b, i64 c) {
    i64 r;
    register i64 r10 __asm__("r10") = 0;
    __asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10) : "rcx", "r11", "memory");
    return r;
}

static i64 sys1(i64 n, i64 a) {
    return sys3(n, a, 0, 0);
}

static u32 largo_texto(const u8 *s) {
    u32 n = 0;
    while (s[n]) n++;
    return n;
}

static void escribir_error(const char *s) {
    u32 n = largo_texto((const u8 *)s);
    sys3(1, 2, (i64)s, n);
}

static void copiar(u8 *d, const u8 *s, u32 n) {
    u32 i;
    for (i = 0; i < n; i++) d[i] = s[i];
}

static int igual(const u8 *a, const u8 *b, u32 n) {
    u32 i;
    for (i = 0; i < n; i++) {
        if (a[i] != b[i]) return 0;
    }
    return 1;
}

static int igual_str(const u8 *a, u32 n, const char *b) {
    u32 m = largo_texto((const u8 *)b);
    return n == m && igual(a, (const u8 *)b, n);
}

static void emitir(u8 b) {
    if (largo_codigo < MAX_CODIGO) codigo[largo_codigo++] = b;
}

static void emitir_u32(u32 v) {
    emitir((u8)(v & 255));
    emitir((u8)((v >> 8) & 255));
    emitir((u8)((v >> 16) & 255));
    emitir((u8)((v >> 24) & 255));
}

static void emitir_u64(u64 v) {
    int i;
    for (i = 0; i < 8; i++) emitir((u8)((v >> (i * 8)) & 255));
}

static void emitir_parche(u32 *parche) {
    *parche = largo_codigo;
    emitir_u32(0);
}

static int buscar_etiqueta(const u8 *nombre, u32 largo) {
    u32 i;
    for (i = 0; i < n_etiquetas; i++) {
        if (etiquetas[i].largo == largo && igual(etiquetas[i].nombre, nombre, largo)) return (int)i;
    }
    return -1;
}

static int agregar_etiqueta(const u8 *nombre, u32 largo, u32 destino) {
    Etiqueta *e;
    if (n_etiquetas >= MAX_ETIQUETAS || largo >= MAX_NOMBRE) return 0;
    if (buscar_etiqueta(nombre, largo) >= 0) return 0;
    e = &etiquetas[n_etiquetas++];
    copiar(e->nombre, nombre, largo);
    e->largo = largo;
    e->destino = destino;
    e->parche = 0;
    return 1;
}

static int buscar_nombre(const u8 *nombre, u32 largo) {
    u32 i;
    for (i = 0; i < n_nombres; i++) {
        if (nombres[i].largo == largo && igual(nombres[i].nombre, nombre, largo)) return (int)i;
    }
    return -1;
}

static u32 usar_nombre(const u8 *nombre, u32 largo) {
    int i = buscar_nombre(nombre, largo);
    if (i >= 0) return (u32)i;
    if (n_nombres >= MAX_NOMBRES || largo == 0 || largo >= MAX_NOMBRE_NOM) return 0;
    copiar(nombres[n_nombres].nombre, nombre, largo);
    nombres[n_nombres].largo = largo;
    nombres[n_nombres].direccion = NOMBRES_BASE + (u64)n_nombres * 8;
    return n_nombres++;
}

static u32 trim_ini(const u8 *s, u32 ini, u32 fin) {
    while (ini < fin && (s[ini] == ' ' || s[ini] == '\t' || s[ini] == '\r')) ini++;
    return ini;
}

static u32 trim_fin(const u8 *s, u32 ini, u32 fin) {
    while (fin > ini && (s[fin - 1] == ' ' || s[fin - 1] == '\t' || s[fin - 1] == '\r')) fin--;
    return fin;
}

static int palabra_numero(const u8 *s, u32 n, u64 *v) {
    struct { const char *t; u64 v; } tab[] = {
        {"nada",0},{"cero",0},{"un",1},{"uno",1},{"una",1},{"dos",2},{"tres",3},{"cuatro",4},{"cinco",5},{"seis",6},{"siete",7},{"ocho",8},{"nueve",9},
        {"diez",10},{"once",11},{"doce",12},{"trece",13},{"catorce",14},{"quince",15},{"dieciseis",16},{"dieciséis",16},
        {"diecisiete",17},{"dieciocho",18},{"diecinueve",19},{"veinte",20},{"veintiuno",21},{"veintiún",21},{"veintiun",21},
        {"veintidos",22},{"veintidós",22},{"veintitres",23},{"veintitrés",23},{"veinticuatro",24},{"veinticinco",25},
        {"veintiseis",26},{"veintiséis",26},{"veintisiete",27},{"veintiocho",28},{"veintinueve",29},
        {"treinta",30},{"cuarenta",40},{"cincuenta",50},{"sesenta",60},{"setenta",70},{"ochenta",80},{"noventa",90},
        {"cien",100},{"ciento",100},{"doscientos",200},{"doscientas",200},{"trescientos",300},{"trescientas",300},
        {"cuatrocientos",400},{"cuatrocientas",400},{"quinientos",500},{"quinientas",500},{"seiscientos",600},{"seiscientas",600},
        {"setecientos",700},{"setecientas",700},{"ochocientos",800},{"ochocientas",800},{"novecientos",900},{"novecientas",900},
        {"mil",1000}
    };
    u32 i;
    for (i = 0; i < sizeof(tab)/sizeof(tab[0]); i++) {
        u32 m = largo_texto((const u8 *)tab[i].t);
        if (n == m && igual(s, (const u8 *)tab[i].t, n)) { *v = tab[i].v; return 1; }
    }
    return 0;
}

static int entero(const u8 *s, u32 ini, u32 fin, u64 *v) {
    u64 r = 0;
    u32 i;
    u64 total = 0;
    u64 actual = 0;
    int vio = 0;
    int hay_digitos = 1;
    if (ini >= fin) return 0;
    for (i = ini; i < fin; i++) {
        if (s[i] < '0' || s[i] > '9') { hay_digitos = 0; break; }
        r = r * 10 + (u64)(s[i] - '0');
    }
    if (hay_digitos) { *v = r; return 1; }
    i = ini;
    while (i < fin) {
        u32 j = i;
        u64 p = 0;
        while (j < fin && s[j] != ' ' && s[j] != '\t') j++;
        if (j > i) {
            if (!(j - i == 1 && s[i] == 'y')) {
                if (!palabra_numero(s + i, j - i, &p)) return 0;
                vio = 1;
                if (p == 1000) {
                    if (actual == 0) actual = 1;
                    total += actual * 1000;
                    actual = 0;
                } else if (p == 100 && actual == 0) {
                    actual = 100;
                } else if (p >= 100 && actual == 0) {
                    actual = p;
                } else if (p >= 100 && actual < 100) {
                    actual += p;
                } else {
                    actual += p;
                }
            }
        }
        i = j;
        while (i < fin && (s[i] == ' ' || s[i] == '\t')) i++;
    }
    if (!vio) return 0;
    *v = total + actual;
    return 1;
}

typedef struct {
    u8 nombre[MAX_NOMBRE];
    u32 largo;
    u32 parche;
} Pendiente;

static Pendiente pendientes[MAX_CODIGO / 5];
static u32 n_pendientes;

static void pendiente(const u8 *nombre, u32 largo, u32 parche) {
    Pendiente *p;
    if (n_pendientes >= MAX_CODIGO / 5 || largo >= MAX_NOMBRE) return;
    p = &pendientes[n_pendientes++];
    copiar(p->nombre, nombre, largo);
    p->largo = largo;
    p->parche = parche;
}

static int analizar_linea(const u8 *s, u32 ini, u32 fin) {
    u32 i;
    u32 n;
    if (ini >= fin) return 1;
    if (igual_str(s + ini, fin - ini, "Nace la nada.")) { emitir(OP_NADA); return 1; }
    if (igual_str(s + ini, fin - ini, "Copio la cima.")) { emitir(OP_COPIA); return 1; }
    if (igual_str(s + ini, fin - ini, "Olvido la cima.")) { emitir(OP_OLVIDA); return 1; }
    if (igual_str(s + ini, fin - ini, "Cambio la cima.")) { emitir(OP_CAMBIA); return 1; }
    if (igual_str(s + ini, fin - ini, "Sumo.")) { emitir(OP_SUMA); return 1; }
    if (igual_str(s + ini, fin - ini, "Resto.")) { emitir(OP_RESTA); return 1; }
    if (igual_str(s + ini, fin - ini, "Multiplico.")) { emitir(OP_MULTIPLICA); return 1; }
    if (igual_str(s + ini, fin - ini, "Divido.")) { emitir(OP_DIVIDE); return 1; }
    if (igual_str(s + ini, fin - ini, "Módulo.")) { emitir(OP_MODULO); return 1; }
    if (igual_str(s + ini, fin - ini, "Comparo.")) { emitir(OP_COMPARA); return 1; }
    if (igual_str(s + ini, fin - ini, "Traigo de la memoria.")) { emitir(OP_TRAE); return 1; }
    if (igual_str(s + ini, fin - ini, "Guardo en la memoria.")) { emitir(OP_GUARDA); return 1; }
    if (igual_str(s + ini, fin - ini, "Vuelvo.")) { emitir(OP_VUELVE); return 1; }
    if (igual_str(s + ini, fin - ini, "Traigo el octeto.")) { emitir(OP_TRAE_BYTE); return 1; }
    if (igual_str(s + ini, fin - ini, "Guardo el octeto.")) { emitir(OP_GUARDA_BYTE); return 1; }
    if (igual_str(s + ini, fin - ini, "Escribe el número.")) { emitir(OP_ESCRIBE_NUM); return 1; }
    if (igual_str(s + ini, fin - ini, "Escribe el salto.")) { emitir(OP_ESCRIBE_SALTO); return 1; }
    if (igual_str(s + ini, fin - ini, "Escribe la letra.")) { emitir(OP_ESCRIBE_CHAR); return 1; }
    if (igual_str(s + ini, fin - ini, "Leo un número.")) { emitir(OP_LEE_NUM); return 1; }
    if (igual_str(s + ini, fin - ini, "Leo un signo.")) { emitir(OP_LEE_SIGNO); return 1; }
    if (igual_str(s + ini, fin - ini, "Comparo voces.")) { emitir(OP_VOCES); return 1; }
    if (igual_str(s + ini, fin - ini, "Largo de la voz.")) { emitir(OP_LARGO_VOZ); return 1; }
    if (igual_str(s + ini, fin - ini, "Tras el prefijo.")) { emitir(OP_PREFIJO); return 1; }
    if (igual_str(s + ini, fin - ini, "Tomo el trozo.")) { emitir(OP_TROZO); return 1; }
    if (igual_str(s + ini, fin - ini, "Número de la voz.")) { emitir(OP_NUMERO_VOZ); return 1; }
    if (igual_str(s + ini, fin - ini, "Tomo el verso.")) { emitir(OP_TOMO_VERSO); return 1; }
    if (igual_str(s + ini, fin - ini, "Abro el libro.")) { emitir(OP_TABLA_NUEVA); return 1; }
    if (igual_str(s + ini, fin - ini, "Anoto en el libro.")) { emitir(OP_TABLA_GUARDA); return 1; }
    if (igual_str(s + ini, fin - ini, "Leo del libro.")) { emitir(OP_TABLA_TRAE); return 1; }
    if (igual_str(s + ini, fin - ini, "Abro la lista.")) { emitir(OP_LISTA_NUEVA); return 1; }
    if (igual_str(s + ini, fin - ini, "Sumo a la lista.")) { emitir(OP_LISTA_ANADE); return 1; }
    if (igual_str(s + ini, fin - ini, "Cuento la lista.")) { emitir(OP_LISTA_CUENTA); return 1; }
    if (igual_str(s + ini, fin - ini, "Tomo de la lista.")) { emitir(OP_LISTA_TRAE); return 1; }
    if (igual_str(s + ini, fin - ini, "Leo la voz.")) { emitir(OP_LEE_VOZ); return 1; }
    if (fin - ini > (u32)(sizeof("Nace la voz «") - 1 + 3) &&
        igual(s + ini, (const u8 *)"Nace la voz «", sizeof("Nace la voz «") - 1)) {
        u32 pre = (u32)(sizeof("Nace la voz «") - 1);
        u32 len;
        u32 k;
        if (s[fin - 3] != 0xC2 || s[fin - 2] != 0xBB || s[fin - 1] != '.') return 0;
        len = fin - ini - pre - 3;
        emitir(OP_TEXTO);
        emitir_u32(len);
        for (k = 0; k < len; k++) emitir(s[ini + pre + k]);
        return 1;
    }
    if (fin - ini > (u32)(sizeof("Guardo en ") - 1 + 1) && igual(s + ini, (const u8 *)"Guardo en ", sizeof("Guardo en ") - 1)) {
        if (s[fin - 1] != '.') return 0;
        emitir(OP_GUARDA_NOMBRE);
        emitir_u32(usar_nombre(s + ini + sizeof("Guardo en ") - 1, fin - ini - 1 - (u32)(sizeof("Guardo en ") - 1)));
        return 1;
    }
    if (fin - ini > (u32)(sizeof("Traigo de ") - 1 + 1) && igual(s + ini, (const u8 *)"Traigo de ", sizeof("Traigo de ") - 1)) {
        if (s[fin - 1] != '.') return 0;
        emitir(OP_TRAE_NOMBRE);
        emitir_u32(usar_nombre(s + ini + sizeof("Traigo de ") - 1, fin - ini - 1 - (u32)(sizeof("Traigo de ") - 1)));
        return 1;
    }
    if (fin - ini > (u32)(sizeof("Si la cima es cero, salto a ") - 1 + 1) &&
        igual(s + ini, (const u8 *)"Si la cima es cero, salto a ", sizeof("Si la cima es cero, salto a ") - 1)) {
        u32 parche;
        if (s[fin - 1] != '.') return 0;
        emitir(OP_SALTA_CERO_ES);
        emitir_parche(&parche);
        pendiente(s + ini + sizeof("Si la cima es cero, salto a ") - 1,
                  fin - ini - 1 - (u32)(sizeof("Si la cima es cero, salto a ") - 1), parche);
        return 1;
    }
    if (igual_str(s + ini, fin - ini, "Fin.")) { emitir(OP_FIN); return 1; }

    if (fin - ini > 16 && igual(s + ini, (const u8 *)"Nace el número ", 16)) {
        u64 v;
        if (s[fin - 1] != '.') return 0;
        if (!entero(s, ini + 16, fin - 1, &v)) return 0;
        emitir(OP_NUMERO);
        emitir_u64(v);
        return 1;
    }
    if (fin - ini > 15 && igual(s + ini, (const u8 *)"Nace la letra ", 14)) {
        if (s[fin - 1] != '.' || fin - ini < 16) return 0;
        emitir(OP_LETRA);
        emitir(s[ini + 14]);
        return 1;
    }
    if (fin - ini > 10 && igual(s + ini, (const u8 *)"Etiqueta ", 9)) {
        if (s[fin - 1] != '.') return 0;
        n = fin - ini - 10;
        return agregar_etiqueta(s + ini + 9, n, largo_codigo);
    }
    if (fin - ini > 9 && igual(s + ini, (const u8 *)"Salto a ", 8)) {
        u32 parche;
        if (s[fin - 1] != '.') return 0;
        emitir(OP_SALTA);
        emitir_parche(&parche);
        pendiente(s + ini + 8, fin - ini - 9, parche);
        return 1;
    }
    if (fin - ini > 32 && igual(s + ini, (const u8 *)"Si la cima no es cero, salto a ", 31)) {
        u32 parche;
        if (s[fin - 1] != '.') return 0;
        emitir(OP_SALTA_CERO);
        emitir_parche(&parche);
        pendiente(s + ini + 31, fin - ini - 32, parche);
        return 1;
    }
    if (fin - ini > 17 && igual(s + ini, (const u8 *)"Marco llamada a ", 16)) {
        u32 parche;
        if (s[fin - 1] != '.') return 0;
        emitir(OP_LLAMA);
        emitir_parche(&parche);
        pendiente(s + ini + 16, fin - ini - 17, parche);
        return 1;
    }
    if (fin - ini > 17 && igual(s + ini, (const u8 *)"Pido al sistema ", 16)) {
        u64 v;
        if (s[fin - 1] != '.') return 0;
        if (!entero(s, ini + 16, fin - 1, &v)) return 0;
        emitir(OP_SISTEMA);
        emitir((u8)v);
        return 1;
    }
    for (i = 0; i < fin - ini; i++) {
        if (s[ini + i] == '\n') return 1;
    }
    return 0;
}

static void poner_u32(u8 *d, u32 v) {
    d[0] = (u8)(v & 255);
    d[1] = (u8)((v >> 8) & 255);
    d[2] = (u8)((v >> 16) & 255);
    d[3] = (u8)((v >> 24) & 255);
}

static int compilar(const u8 *src, u32 n) {
    u32 i = 0;
    u32 inicio;
    u32 fin;
    while (i < n) {
        inicio = i;
        while (i < n && src[i] != '\n') i++;
        fin = i;
        if (i < n) i++;
        inicio = trim_ini(src, inicio, fin);
        fin = trim_fin(src, inicio, fin);
        if (!analizar_linea(src, inicio, fin)) return 0;
    }
    for (i = 0; i < n_pendientes; i++) {
        int idx = buscar_etiqueta(pendientes[i].nombre, pendientes[i].largo);
        if (idx < 0) return 0;
        poner_u32(codigo + pendientes[i].parche, etiquetas[idx].destino);
    }
    return 1;
}

static u64 pop(u64 *sp) {
    if (*sp == 0) return 0;
    (*sp)--;
    return pila[*sp];
}

static void push(u64 *sp, u64 v) {
    if (*sp < MAX_PILA) {
        pila[*sp] = v;
        (*sp)++;
    }
}

static u64 memoria_leer(u64 dir) {
    u64 v = 0;
    int k;
    if (dir + 8 > MAX_MEMORIA) return 0;
    for (k = 0; k < 8; k++) v |= ((u64)((u8 *)memoria)[dir + k]) << (8 * k);
    return v;
}

static void memoria_escribir(u64 dir, u64 v) {
    int k;
    if (dir + 8 > MAX_MEMORIA) return;
    for (k = 0; k < 8; k++) ((u8 *)memoria)[dir + k] = (u8)((v >> (8 * k)) & 255);
}

static u64 voz_largo(u64 a) {
    u64 n = 0;
    if (a >= MAX_MEMORIA) return 0;
    while (a + n < MAX_MEMORIA && ((u8 *)memoria)[a + n]) n++;
    return n;
}

static int voz_igual(u64 a, u64 b) {
    u64 i = 0;
    if (a >= MAX_MEMORIA || b >= MAX_MEMORIA) return a == b;
    for (;;) {
        u8 x = ((u8 *)memoria)[a + i];
        u8 y = ((u8 *)memoria)[b + i];
        if (x != y) return 0;
        if (!x) return 1;
        i++;
        if (a + i >= MAX_MEMORIA || b + i >= MAX_MEMORIA) return 0;
    }
}

static int voz_prefijo(u64 texto, u64 pre) {
    u64 i = 0;
    if (texto >= MAX_MEMORIA || pre >= MAX_MEMORIA) return 0;
    for (;;) {
        u8 p = ((u8 *)memoria)[pre + i];
        if (!p) return 1;
        if (texto + i >= MAX_MEMORIA) return 0;
        if (((u8 *)memoria)[texto + i] != p) return 0;
        i++;
    }
}

static u64 arena_tomar(u64 *arena, u64 n) {
    u64 a = (*arena + 7) & ~(u64)7;
    if (a + n > ARENA_TOPE) return 0;
    *arena = a + n;
    return a;
}

static u64 tabla_entrada(u64 cabeza, u64 clave) {
    u64 e = cabeza;
    int guarda = 0;
    while (e && e + 24 <= MAX_MEMORIA && guarda < 1000000) {
        if (voz_igual(memoria_leer(e), clave)) return e;
        e = memoria_leer(e + 16);
        guarda++;
    }
    return 0;
}

static u64 tabla_trae(u64 t, u64 clave) {
    u64 e;
    if (t + 8 > MAX_MEMORIA) return 0;
    e = tabla_entrada(memoria_leer(t), clave);
    return e ? memoria_leer(e + 8) : 0;
}

static void tabla_guarda(u64 *arena, u64 t, u64 clave, u64 valor) {
    u64 e;
    if (t + 8 > MAX_MEMORIA) return;
    e = tabla_entrada(memoria_leer(t), clave);
    if (e) { memoria_escribir(e + 8, valor); return; }
    e = arena_tomar(arena, 24);
    if (!e) return;
    memoria_escribir(e, clave);
    memoria_escribir(e + 8, valor);
    memoria_escribir(e + 16, memoria_leer(t));
    memoria_escribir(t, e);
}

static u64 lista_nueva(u64 *arena) {
    u64 l = arena_tomar(arena, 24);
    if (!l) return 0;
    memoria_escribir(l, 0);
    memoria_escribir(l + 8, 0);
    memoria_escribir(l + 16, 0);
    return l;
}

static void lista_anade(u64 *arena, u64 l, u64 valor) {
    u64 e;
    if (l + 24 > MAX_MEMORIA) return;
    e = arena_tomar(arena, 16);
    if (!e) return;
    memoria_escribir(e, valor);
    memoria_escribir(e + 8, 0);
    if (!memoria_leer(l + 8)) memoria_escribir(l + 8, e);
    else memoria_escribir(memoria_leer(l + 16) + 8, e);
    memoria_escribir(l + 16, e);
    memoria_escribir(l, memoria_leer(l) + 1);
}

static u64 lista_trae(u64 l, u64 indice) {
    u64 e, i;
    if (l + 24 > MAX_MEMORIA) return 0;
    e = memoria_leer(l + 8);
    for (i = 0; e && i < indice; i++) {
        e = memoria_leer(e + 8);
        if (e + 16 > MAX_MEMORIA) return 0;
    }
    return (e && e + 16 <= MAX_MEMORIA) ? memoria_leer(e) : 0;
}

static u8 buf_ent[65536];
static u32 pos_ent;
static u32 len_ent;
static int empuje_ent = -1;

static int ent_siguiente(void) {
    if (empuje_ent >= 0) {
        int c = empuje_ent;
        empuje_ent = -1;
        return c;
    }
    if (pos_ent >= len_ent) {
        i64 r = sys3(0, 0, (i64)buf_ent, sizeof(buf_ent));
        if (r <= 0) {
            pos_ent = 0;
            len_ent = 0;
            return -1;
        }
        len_ent = (u32)r;
        pos_ent = 0;
    }
    return buf_ent[pos_ent++];
}

static int espacio(int c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

static int leer_num_vm(u64 *out) {
    int c;
    int signo = 1;
    u64 v = 0;
    u8 palabra[64];
    u32 lp = 0;
    do {
        c = ent_siguiente();
        if (c < 0) return 1;
    } while (espacio(c));
    if (c == '-') {
        signo = -1;
        c = ent_siguiente();
        if (c < 0) return 1;
    }
    if (c >= '0' && c <= '9') {
        while (c >= '0' && c <= '9') {
            v = v * 10 + (u64)(c - '0');
            c = ent_siguiente();
        }
        if (c >= 0) empuje_ent = c;
        *out = signo > 0 ? v : 0 - v;
        return 0;
    }
    while (c > 0 && !espacio(c) && lp + 1 < sizeof(palabra)) {
        palabra[lp++] = (u8)c;
        c = ent_siguiente();
    }
    if (c == '\r') c = ent_siguiente();
    if (c == ' ' || c == '\t') {
    } else if (c == '\n') {
    } else if (c >= 0) empuje_ent = c;
    palabra[lp] = 0;
    if (lp > 0) {
        u64 pv = 0;
        if (palabra_numero(palabra, lp, &pv)) { *out = pv; return 0; }
    }
    *out = 0;
    return 0;
}

static int leer_signo_vm(u64 *out) {
    int c;
    do {
        c = ent_siguiente();
        if (c < 0) return 1;
    } while (espacio(c));
    *out = (u64)c;
    return 0;
}

static void escribir_num_vm(u64 v) {
    u8 inv[32];
    u8 sal[34];
    int n = 0;
    int k = 0;
    i64 x = (i64)v;
    if (x < 0) {
        sal[k++] = '-';
        x = -x;
    }
    if (x == 0) inv[n++] = '0';
    while (x > 0) {
        inv[n++] = (u8)('0' + (x % 10));
        x /= 10;
    }
    while (n > 0) sal[k++] = inv[--n];
    sys3(1, 1, (i64)sal, k);
}

static int ejecutar(const u8 *bc, u32 n) {
    u64 sp = 0;
    u32 pc = 0;
    u32 pasos = 0;
    u32 profundidad = 0;
    u32 tex_pool = 0xE00000u;
    u64 arena = ARENA_BASE;
    while (pc < n) {
        u8 op = bc[pc++];
        u64 a, b, r;
        u32 dir;
        switch (op) {
            case OP_NADA: push(&sp, 0); break;
            case OP_NUMERO:
                if (pc + 8 > n) return 0;
                a = 0;
                { int k; for (k = 0; k < 8; k++) a |= ((u64)bc[pc + k]) << (8 * k); }
                pc += 8;
                push(&sp, a);
                break;
            case OP_LETRA:
                if (pc >= n) return 0;
                push(&sp, bc[pc++]);
                break;
            case OP_COPIA: a = pop(&sp); push(&sp, a); push(&sp, a); break;
            case OP_OLVIDA: pop(&sp); break;
            case OP_CAMBIA: a = pop(&sp); b = pop(&sp); push(&sp, a); push(&sp, b); break;
            case OP_SUMA: b = pop(&sp); a = pop(&sp); push(&sp, a + b); break;
            case OP_RESTA: b = pop(&sp); a = pop(&sp); push(&sp, a - b); break;
            case OP_MULTIPLICA: b = pop(&sp); a = pop(&sp); push(&sp, a * b); break;
            case OP_DIVIDE: b = pop(&sp); a = pop(&sp); push(&sp, b == 0 ? 0 : a / b); break;
            case OP_MODULO: b = pop(&sp); a = pop(&sp); push(&sp, b == 0 ? 0 : a % b); break;
            case OP_COMPARA:
                b = pop(&sp); a = pop(&sp);
                push(&sp, a < b ? (u64)-1 : (a > b ? 1 : 0));
                break;
            case OP_TRAE:
                a = pop(&sp);
                if (a + 8 <= MAX_MEMORIA) {
                    u64 v = 0; int k;
                    for (k = 0; k < 8; k++) v |= ((u64)((u8 *)memoria)[a + k]) << (8 * k);
                    push(&sp, v);
                } else push(&sp, 0);
                break;
            case OP_GUARDA:
                a = pop(&sp); b = pop(&sp);
                if (a + 8 <= MAX_MEMORIA) {
                    int k;
                    for (k = 0; k < 8; k++) ((u8 *)memoria)[a + k] = (u8)((b >> (8 * k)) & 255);
                }
                break;
            case OP_SALTA:
                if (pc + 4 > n) return 0;
                dir = (u32)bc[pc] | ((u32)bc[pc + 1] << 8) | ((u32)bc[pc + 2] << 16) | ((u32)bc[pc + 3] << 24);
                pc = dir;
                break;
            case OP_SALTA_CERO:
                if (pc + 4 > n) return 0;
                dir = (u32)bc[pc] | ((u32)bc[pc + 1] << 8) | ((u32)bc[pc + 2] << 16) | ((u32)bc[pc + 3] << 24);
                pc += 4;
                a = pop(&sp);
                if (a != 0) pc = dir;
                break;
            case OP_LLAMA:
                if (pc + 4 > n) return 0;
                dir = (u32)bc[pc] | ((u32)bc[pc + 1] << 8) | ((u32)bc[pc + 2] << 16) | ((u32)bc[pc + 3] << 24);
                pc += 4;
                if (profundidad >= 4096) {
                    push(&sp, 0);
                    break;
                }
                push(&sp, (u64)pc);
                profundidad++;
                pc = dir;
                break;
            case OP_VUELVE:
                a = pop(&sp);
                if (profundidad > 0) profundidad--;
                pc = (u32)a;
                break;
            case OP_SISTEMA:
                if (pc >= n) return 0;
                b = bc[pc++];
                a = pop(&sp);
                r = 0;
                { u64 x = pop(&sp); u64 y = pop(&sp);
                  if ((b == 0 || b == 1 || b == 2 || b == 257) && x < MAX_MEMORIA) x += (u64)memoria;
                  if ((b == 2 || b == 257) && a < MAX_MEMORIA) a += (u64)memoria;
                  r = (u64)sys3((i64)b, (i64)a, (i64)x, (i64)y); }
                push(&sp, r);
                break;
            case OP_GUARDA_NOMBRE:
                if (pc + 4 > n) return 0;
                dir = (u32)bc[pc] | ((u32)bc[pc + 1] << 8) | ((u32)bc[pc + 2] << 16) | ((u32)bc[pc + 3] << 24);
                pc += 4;
                a = pop(&sp);
                memoria_escribir(NOMBRES_BASE + (u64)dir * 8, a);
                break;
            case OP_TRAE_NOMBRE:
                if (pc + 4 > n) return 0;
                dir = (u32)bc[pc] | ((u32)bc[pc + 1] << 8) | ((u32)bc[pc + 2] << 16) | ((u32)bc[pc + 3] << 24);
                pc += 4;
                push(&sp, memoria_leer(NOMBRES_BASE + (u64)dir * 8));
                break;
            case OP_TRAE_BYTE:
                a = pop(&sp);
                push(&sp, a < MAX_MEMORIA ? (u64)((u8 *)memoria)[a] : 0);
                break;
            case OP_GUARDA_BYTE:
                a = pop(&sp);
                b = pop(&sp);
                if (a < MAX_MEMORIA) ((u8 *)memoria)[a] = (u8)(b & 255);
                break;
            case OP_SALTA_CERO_ES:
                if (pc + 4 > n) return 0;
                dir = (u32)bc[pc] | ((u32)bc[pc + 1] << 8) | ((u32)bc[pc + 2] << 16) | ((u32)bc[pc + 3] << 24);
                pc += 4;
                a = pop(&sp);
                if (a == 0) pc = dir;
                break;
            case OP_ESCRIBE_NUM:
                a = pop(&sp);
                escribir_num_vm(a);
                break;
            case OP_ESCRIBE_SALTO:
                { u8 nl = '\n'; sys3(1, 1, (i64)&nl, 1); }
                break;
            case OP_ESCRIBE_CHAR:
                a = pop(&sp);
                { u8 ch = (u8)(a & 255); sys3(1, 1, (i64)&ch, 1); }
                break;
            case OP_LEE_NUM:
                a = 0;
                if (leer_num_vm(&a)) return 1;
                push(&sp, a);
                break;
            case OP_LEE_SIGNO:
                a = 0;
                if (leer_signo_vm(&a)) return 1;
                push(&sp, a);
                break;
            case OP_TEXTO:
                if (pc + 4 > n) return 0;
                dir = (u32)bc[pc] | ((u32)bc[pc + 1] << 8) | ((u32)bc[pc + 2] << 16) | ((u32)bc[pc + 3] << 24);
                pc += 4;
                if (pc + dir > n) return 0;
                if (tex_pool + dir + 1 > MAX_MEMORIA) { push(&sp, 0); pc += dir; break; }
                for (a = 0; a < dir; a++) ((u8 *)memoria)[tex_pool + a] = bc[pc + a];
                ((u8 *)memoria)[tex_pool + dir] = 0;
                push(&sp, tex_pool);
                tex_pool += dir + 1;
                pc += dir;
                break;
            case OP_VOCES: {
                u64 x = pop(&sp), y = pop(&sp);
                push(&sp, voz_igual(x, y) ? 0 : 1);
                break;
            }
            case OP_LARGO_VOZ:
                a = pop(&sp);
                push(&sp, voz_largo(a));
                break;
            case OP_PREFIJO:
                b = pop(&sp);
                a = pop(&sp);
                push(&sp, voz_prefijo(a, b) ? a + voz_largo(b) : 0);
                break;
            case OP_TROZO: {
                u64 len = pop(&sp), ini = pop(&sp), dst;
                if (ini >= MAX_MEMORIA || len > MAX_MEMORIA - ini) { push(&sp, 0); break; }
                dst = arena_tomar(&arena, len + 1);
                if (!dst) { push(&sp, 0); break; }
                for (a = 0; a < len; a++) ((u8 *)memoria)[dst + a] = ((u8 *)memoria)[ini + a];
                ((u8 *)memoria)[dst + len] = 0;
                push(&sp, dst);
                break;
            }
            case OP_NUMERO_VOZ: {
                u64 v = 0, p = pop(&sp);
                if (p < MAX_MEMORIA) {
                    while (p < MAX_MEMORIA) {
                        u8 c = ((u8 *)memoria)[p];
                        if (c < '0' || c > '9') break;
                        v = v * 10 + (u64)(c - '0');
                        p++;
                    }
                }
                push(&sp, v);
                break;
            }
            case OP_TOMO_VERSO: {
                u64 ini = pop(&sp), fin, nxt, dst;
                u64 k;
                if (ini >= MAX_MEMORIA || ((u8 *)memoria)[ini] == 0) {
                    push(&sp, ini);
                    push(&sp, 0);
                    break;
                }
                fin = ini;
                while (fin < MAX_MEMORIA && ((u8 *)memoria)[fin] && ((u8 *)memoria)[fin] != '\n') fin++;
                nxt = (fin < MAX_MEMORIA && ((u8 *)memoria)[fin] == '\n') ? fin + 1 : fin;
                dst = arena_tomar(&arena, fin - ini + 1);
                if (!dst) { push(&sp, nxt); push(&sp, 0); break; }
                for (k = 0; k < fin - ini; k++) ((u8 *)memoria)[dst + k] = ((u8 *)memoria)[ini + k];
                ((u8 *)memoria)[dst + fin - ini] = 0;
                push(&sp, nxt);
                push(&sp, dst);
                break;
            }
            case OP_TABLA_NUEVA:
                a = arena_tomar(&arena, 8);
                if (a) memoria_escribir(a, 0);
                push(&sp, a);
                break;
            case OP_TABLA_GUARDA:
                r = pop(&sp);
                b = pop(&sp);
                a = pop(&sp);
                tabla_guarda(&arena, a, b, r);
                break;
            case OP_TABLA_TRAE:
                b = pop(&sp);
                a = pop(&sp);
                push(&sp, tabla_trae(a, b));
                break;
            case OP_LISTA_NUEVA:
                push(&sp, lista_nueva(&arena));
                break;
            case OP_LISTA_ANADE:
                r = pop(&sp);
                a = pop(&sp);
                lista_anade(&arena, a, r);
                break;
            case OP_LISTA_CUENTA:
                a = pop(&sp);
                push(&sp, a + 24 <= MAX_MEMORIA ? memoria_leer(a) : 0);
                break;
            case OP_LISTA_TRAE:
                b = pop(&sp);
                a = pop(&sp);
                push(&sp, lista_trae(a, b));
                break;
            case OP_LEE_VOZ: {
                u64 base = arena_tomar(&arena, 1);
                u64 total = 0;
                if (!base) { push(&sp, 0); break; }
                for (;;) {
                    int c = ent_siguiente();
                    if (c < 0) break;
                    if (c == '\n') break;
                    if (c == '\r') continue;
                    if (base + total + 1 >= ARENA_TOPE) break;
                    ((u8 *)memoria)[base + total] = (u8)c;
                    total++;
                }
                while (total > 0) {
                    u8 c = ((u8 *)memoria)[base + total - 1];
                    if (c == ' ' || c == '\t') total--;
                    else break;
                }
                {
                    u64 inicio = 0;
                    while (inicio < total) {
                        u8 c = ((u8 *)memoria)[base + inicio];
                        if (c == ' ' || c == '\t') inicio++;
                        else break;
                    }
                    if (inicio > 0) {
                        u64 k;
                        for (k = 0; k < total - inicio; k++) ((u8 *)memoria)[base + k] = ((u8 *)memoria)[base + inicio + k];
                        total -= inicio;
                    }
                }
                ((u8 *)memoria)[base + total] = 0;
                arena = base + total + 1;
                push(&sp, base);
                break;
            }
            case OP_FIN: return 1;
            default: return 0;
        }
        pasos++;
        if (pasos == 0) return 1;
    }
    return 1;
}

static i64 leer_todo(i64 fd, u8 *buf, u32 max) {
    u32 total = 0;
    while (total < max) {
        i64 r = sys3(0, fd, (i64)(buf + total), max - total);
        if (r <= 0) break;
        total += (u32)r;
    }
    return (i64)total;
}

static int escribir_todo(i64 fd, const u8 *buf, u32 n) {
    u32 hecho = 0;
    while (hecho < n) {
        i64 r = sys3(1, fd, (i64)(buf + hecho), n - hecho);
        if (r <= 0) return 0;
        hecho += (u32)r;
    }
    return 1;
}

int prosodia_main(void) {
    i64 n_self = sys3(2, (i64)"/proc/self/exe", 0, 0);
    i64 tam;
    if (n_self < 0) { escribir_error("SEM_ERR\n"); return 2; }
    tam = sys3(0, n_self, (i64)archivo_propio, sizeof(archivo_propio));
    sys1(3, n_self);
    if (tam < 13) { escribir_error("SEM_ERR\n"); return 2; }
    if (tam > 13 && igual(archivo_propio + tam - 5, (const u8 *)"PRSB1", 5)) {
        u64 largo = 0;
        int k;
        for (k = 0; k < 8; k++) largo |= ((u64)archivo_propio[tam - 13 + k]) << (8 * k);
        if (largo > MAX_CODIGO || tam < 13 + (i64)largo) { escribir_error("SEM_ERR\n"); return 2; }
        return ejecutar(archivo_propio + tam - 13 - (i64)largo, (u32)largo) ? 0 : 2;
    }
    {
        i64 n = leer_todo(0, entrada, sizeof(entrada));
        if (n < 0) { escribir_error("SEM_ERR\n"); return 2; }
        if (!compilar(entrada, (u32)n)) { escribir_error("SEM_ERR\n"); return 2; }
    }
    {
        u32 total = (u32)tam;
        u32 i;
        copiar(salida, archivo_propio, (u32)tam);
        copiar(salida + total, codigo, largo_codigo);
        total += largo_codigo;
        for (i = 0; i < 8; i++) salida[total++] = (u8)(((u64)largo_codigo >> (8 * i)) & 255);
        copiar(salida + total, (const u8 *)"PRSB1", 5);
        total += 5;
        if (!escribir_todo(1, salida, total)) return 2;
    }
    return 0;
}
