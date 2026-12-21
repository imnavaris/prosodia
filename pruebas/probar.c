#include "../consola/funciones.h"
#include "../consola/lengua.h"
#include "../consola/mundo.h"
#include "mutaciones/difusor.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct {
    int estado;
    Buffer salida;
    Buffer error;
} Resultado;

static void fallo(const char *aviso) {
    fprintf(stderr, "Fallo: %s\n", aviso);
    exit(1);
}

static void exigir(int condicion, const char *aviso) {
    if (!condicion) fallo(aviso);
}

static void obtener_raiz(char *destino, size_t largo) {
    ssize_t n = readlink("/proc/self/exe", destino, largo - 1);
    if (n <= 0 || (size_t)n >= largo) strcpy(destino, ".");
    else {
        destino[n] = 0;
        char *barra = strrchr(destino, '/');
        if (barra) *barra = 0;
        else strcpy(destino, ".");
    }
}

static void ejecutar_resultado(const char *programa, const unsigned char *entrada, size_t largo, Resultado *r) {
    memset(r, 0, sizeof *r);
    if (ejecutar_proceso(programa, entrada, largo, &r->salida, &r->error, &r->estado)) fallo("No se pudo ejecutar el proceso");
}

static void liberar_resultado(Resultado *r) {
    buffer_liberar(&r->salida);
    buffer_liberar(&r->error);
}

static void comparar_compiladores(const unsigned char *entrada, size_t largo, Resultado *elegido) {
    Resultado a, b;
    ejecutar_resultado("binarios/prosodiac_etapa0", entrada, largo, &a);
    ejecutar_resultado("binarios/prosodiac_etapa2", entrada, largo, &b);
    exigir(a.estado == 0 || a.estado == 1, "Terminación anómala");
    exigir((a.error.largo > 0) == (a.estado != 0), "Diagnóstico ausente o inesperado");
    exigir(b.estado == 0 || b.estado == 1, "Terminación anómala");
    exigir((b.error.largo > 0) == (b.estado != 0), "Diagnóstico ausente o inesperado");
    exigir(a.estado == b.estado, "Discrepancia entre compiladores");
    exigir(a.salida.largo == b.salida.largo &&
           (!a.salida.largo || memcmp(a.salida.datos, b.salida.datos, a.salida.largo) == 0),
           "Discrepancia entre compiladores");
    exigir(a.error.largo == b.error.largo &&
           (!a.error.largo || memcmp(a.error.datos, b.error.datos, a.error.largo) == 0),
           "Discrepancia entre compiladores");
    *elegido = a;
    liberar_resultado(&b);
}

static int termina_en(const char *nombre, const char *sufijo) {
    size_t a = strlen(nombre), b = strlen(sufijo);
    return a >= b && strcmp(nombre + a - b, sufijo) == 0;
}

static char **listar_prs(const char *carpeta, size_t *cantidad) {
    struct dirent **lista = NULL;
    int n = scandir(carpeta, &lista, NULL, alphasort);
    if (n < 0) fallo("No se pudo leer el directorio de pruebas");
    char **rutas = calloc((size_t)n, sizeof(char *));
    if (!rutas) fallo("Sin memoria");
    size_t total = 0;
    for (int i = 0; i < n; i++) {
        if (termina_en(lista[i]->d_name, ".prs")) {
            size_t l = strlen(carpeta) + strlen(lista[i]->d_name) + 2;
            rutas[total] = malloc(l);
            if (!rutas[total]) fallo("Sin memoria");
            snprintf(rutas[total], l, "%s/%s", carpeta, lista[i]->d_name);
            total++;
        }
        free(lista[i]);
    }
    free(lista);
    *cantidad = total;
    return rutas;
}

static void liberar_lista(char **rutas, size_t cantidad) {
    for (size_t i = 0; i < cantidad; i++) free(rutas[i]);
    free(rutas);
}

static const char *nombre_base(const char *ruta) {
    const char *barra = strrchr(ruta, '/');
    return barra ? barra + 1 : ruta;
}

static void probar_casos(const char *clase, int validos, const Vocabulario *v) {
    size_t cantidad = 0;
    char carpeta[256];
    snprintf(carpeta, sizeof carpeta, "pruebas/%s", clase);
    char **rutas = listar_prs(carpeta, &cantidad);
    exigir(cantidad == 100, clase);
    for (size_t i = 0; i < cantidad; i++) {
        Buffer datos = {0};
        if (leer_archivo(rutas[i], &datos)) fallo("No se pudo leer un caso");
        Buffer fuente = {0};
        Diagnostico d;
        memset(&d, 0, sizeof d);
        int estado = verificar(datos.datos, datos.largo, v, &fuente, &d);
        if (validos) {
            exigir(estado == 0, rutas[i]);
            Resultado r;
            comparar_compiladores(fuente.datos, fuente.largo, &r);
            exigir(r.estado == 0, rutas[i]);
            char plantilla[] = "binarios/.probar-programa-XXXXXX";
            int fd = mkstemp(plantilla);
            exigir(fd >= 0, "No se pudo crear el programa temporal");
            size_t escrito = 0;
            while (escrito < r.salida.largo) {
                ssize_t n = write(fd, r.salida.datos + escrito, r.salida.largo - escrito);
                if (n < 0) {
                    if (errno == EINTR) continue;
                    fallo("No se pudo escribir el programa temporal");
                }
                escrito += (size_t)n;
            }
            exigir(fchmod(fd, 0700) == 0, "No se pudo marcar el ejecutable");
            close(fd);
            Resultado salida;
            ejecutar_resultado(plantilla, NULL, 0, &salida);
            unlink(plantilla);
            exigir(salida.estado == 0, rutas[i]);
            const char *base = nombre_base(rutas[i]);
            const char *guion = strchr(base, '-');
            int veces = guion ? atoi(guion + 1) : -1;
            const char frase[] = "Canta la luz sobre el río.\n";
            size_t largo_frase = sizeof frase - 1;
            size_t esperado = (size_t)veces * largo_frase;
            exigir(veces >= 0 && salida.salida.largo == esperado, rutas[i]);
            for (size_t k = 0; k < (size_t)veces; k++) {
                exigir(memcmp(salida.salida.datos + k * largo_frase, frase, largo_frase) == 0, rutas[i]);
            }
            liberar_resultado(&salida);
            liberar_resultado(&r);
            buffer_liberar(&fuente);
            buffer_liberar(&datos);
            continue;
        }
        exigir(estado != 0, rutas[i]);
        const char *base = nombre_base(rutas[i]);
        const char *guion = strchr(base, '-');
        exigir(guion != NULL, rutas[i]);
        size_t largo_esperado = (size_t)(guion - base);
        exigir(strlen(d.codigo) == largo_esperado && strncmp(d.codigo, base, largo_esperado) == 0, rutas[i]);
        buffer_liberar(&fuente);
        buffer_liberar(&datos);
    }
    liberar_lista(rutas, cantidad);
    printf("Casos %s: 100/100\n", clase);
    fflush(stdout);
}

static void probar_determinismo(const Vocabulario *v) {
    const char *rutas[] = { "binarios/nucleo.prs", "ejemplos/ronda.prs" };
    for (size_t i = 0; i < 2; i++) {
        Buffer datos = {0};
        if (leer_archivo(rutas[i], &datos)) fallo("No se pudo leer el ejemplo de determinismo");
        char nombre[128];
        const char *base = nombre_base(rutas[i]);
        snprintf(nombre, sizeof nombre, "%.*s", (int)(strlen(base) - 4), base);
        char ruta_hash[256];
        snprintf(ruta_hash, sizeof ruta_hash, "pruebas/determinismo/%s.sha256", nombre);
        Buffer archivo_hash = {0};
        if (leer_archivo(ruta_hash, &archivo_hash)) fallo("No se pudo leer el hash esperado");
        char esperado[128];
        size_t largo_esperado = archivo_hash.largo;
        while (largo_esperado && (archivo_hash.datos[largo_esperado - 1] == '\n' ||
                                  archivo_hash.datos[largo_esperado - 1] == '\r' ||
                                  archivo_hash.datos[largo_esperado - 1] == ' ')) largo_esperado--;
        if (largo_esperado >= sizeof esperado) largo_esperado = sizeof esperado - 1;
        memcpy(esperado, archivo_hash.datos, largo_esperado);
        esperado[largo_esperado] = 0;
        buffer_liberar(&archivo_hash);
        for (int corrida = 0; corrida < 10; corrida++) {
            Buffer imagen = {0};
            Diagnostico d;
            memset(&d, 0, sizeof d);
            if (traducir_formato(datos.datos, datos.largo, v, ".", 0, &imagen, &d)) {
                fprintf(stderr, "%s:%d:%d: %s: %s\n", rutas[i], d.linea, d.columna, d.codigo, d.ayuda);
                fallo("Falló la traducción de determinismo");
            }
            char hex[65];
            sha256_hex(imagen.datos, imagen.largo, hex);
            exigir(strcmp(hex, esperado) == 0, rutas[i]);
            buffer_liberar(&imagen);
        }
        printf("%s 10/10 ELF: %s\n", rutas[i], esperado);
        fflush(stdout);
        buffer_liberar(&datos);
    }
}

static void probar_limite(void) {
    const char *frase = "Descansa el mundo.\n";
    size_t largo_frase = strlen(frase);
    size_t longitudes[] = { 65535, 65536, 65537 };
    for (size_t i = 0; i < 3; i++) {
        size_t total = longitudes[i];
        unsigned char *datos = malloc(total);
        if (!datos) fallo("Sin memoria");
        memset(datos, '\n', total - largo_frase);
        memcpy(datos + total - largo_frase, frase, largo_frase);
        Resultado r;
        comparar_compiladores(datos, total, &r);
        exigir(r.estado == (int)(total >= 65536), "Límite de entrada");
        liberar_resultado(&r);
        free(datos);
    }
}

static int nodo_disponible(void) {
    pid_t pid = fork();
    if (pid < 0) return 0;
    if (pid == 0) {
        int fd = open("/dev/null", 1);
        if (fd >= 0) {
            dup2(fd, STDOUT_FILENO);
            dup2(fd, STDERR_FILENO);
            if (fd > 2) close(fd);
        }
        execlp("node", "node", "--version", (char *)NULL);
        _exit(127);
    }
    int estado = 0;
    while (waitpid(pid, &estado, 0) < 0) {
        if (errno != EINTR) return 0;
    }
    return WIFEXITED(estado) && WEXITSTATUS(estado) == 0;
}

static void probar_wasm(void) {
    if (!nodo_disponible()) {
        printf("WASM: node no disponible; pruebas de ejecución omitidas.\n");
        fflush(stdout);
        return;
    }
    pid_t pid = fork();
    if (pid < 0) fallo("No se pudo lanzar Node");
    if (pid == 0) {
        execlp("node", "node", "pruebas/wasm/probar.mjs", (char *)NULL);
        _exit(127);
    }
    int estado = 0;
    while (waitpid(pid, &estado, 0) < 0) {
        if (errno != EINTR) fallo("Espera interrumpida");
    }
    exigir(WIFEXITED(estado) && WEXITSTATUS(estado) == 0, "Pruebas WebAssembly");
}

static void probar_lexico(void) {
    Diccionario dic;
    exigir(cargar_diccionario(".", &dic) == 0, "No se pudo cargar el léxico masivo");
    exigir(dic.cantidad >= 570000, "El léxico debe superar 570000 formas");
    struct { const char *palabra; int silabas; int tonica; } casos[] = {
        { "corazón", 3, 3 }, { "poesía", 4, 3 }, { "guerra", 2, 1 }, { "río", 2, 1 },
        { "rio", 1, 1 }, { "árbol", 2, 1 }, { "canción", 2, 2 }, { "ventana", 3, 2 }
    };
    for (size_t i = 0; i < sizeof casos / sizeof casos[0]; i++) {
        int s = 0, t = 0;
        silabear(casos[i].palabra, &s, &t);
        exigir(s == casos[i].silabas && t == casos[i].tonica, casos[i].palabra);
    }
    Morfema mc, md, ma, mu;
    analizar_morfema(&dic, "cantando", 1, 1, &mc);
    analizar_morfema(&dic, "desvaneció", 1, 1, &md);
    analizar_morfema(&dic, "CASA", 1, 1, &ma);
    analizar_morfema(&dic, "zurumbático", 1, 1, &mu);
    exigir(strcmp(mc.lema, "cantar") == 0 && strcmp(mc.categoria, "Verbo") == 0, "Flexión verbal masiva");
    exigir(strcmp(md.lema, "desvanecer") == 0 && strcmp(md.categoria, "Verbo") == 0, "Flexión acentuada");
    Morfema ma2, madv, madj, mfunc;
    analizar_morfema(&dic, "casa", 1, 1, &ma2);
    exigir(strcmp(ma.lema, ma2.lema) == 0 && strcmp(ma.categoria, ma2.categoria) == 0, "Mayúsculas plegadas");
    analizar_morfema(&dic, "despacio", 1, 1, &madv);
    analizar_morfema(&dic, "abandonada", 1, 1, &madj);
    analizar_morfema(&dic, "aunque", 1, 1, &mfunc);
    exigir(madv.conocida && strcmp(madv.categoria, "Adverbio") == 0, "Adverbios del léxico ampliado");
    exigir(madj.conocida && strcmp(madj.categoria, "Adjetivo") == 0, "Participios flexivos del léxico ampliado");
    exigir(mfunc.conocida && strcmp(mfunc.categoria, "Funcional") == 0, "Palabras funcionales del léxico ampliado");
    int cantidad = dic.cantidad;
    exigir(!mu.conocida && strcmp(mu.lema, "zurumbático") == 0, "Palabra desconocida estable");
    liberar_diccionario(&dic);
    printf("Léxico: %d formas masivas, categorías, tildes y mayúsculas.\n", cantidad);
    fflush(stdout);
}

static void probar_mundo(void) {
    Diccionario dic;
    exigir(cargar_diccionario(".", &dic) == 0, "No se pudo cargar el diccionario");
    const char *benedetti =
        "La torre se desvaneció pudriéndose hasta el infinito.\n"
        "Ahí fue el mar el culpable.\n";
    Mundo m;
    Diagnostico d;
    memset(&d, 0, sizeof d);
    exigir(analizar_mundo((const unsigned char *)benedetti, strlen(benedetti), &dic, &m, &d) == 0,
           "Poema libre rechazado");
    exigir(m.cantidad_entidades == 2, "El poema libre debe dar dos entidades");
    int hay_torre = 0, hay_mar = 0, hay_desvanecer = 0, hay_causa = 0, hay_extra = 0;
    for (int i = 0; i < m.cantidad_entidades; i++) {
        if (strcmp(m.entidades[i].palabra, "torre") == 0) hay_torre = 1;
        if (strcmp(m.entidades[i].palabra, "mar") == 0) hay_mar = 1;
    }
    for (int i = 0; i < m.cantidad_reglas; i++) {
        if (m.reglas[i].accion == ACC_DESVANECER && m.reglas[i].extension >= 4.0) hay_desvanecer = 1;
        if (m.reglas[i].accion == ACC_CAUSAR && m.reglas[i].causa_de >= 0) hay_causa = 1;
        if (m.reglas[i].accion != ACC_CAUSAR && m.reglas[i].accion != ACC_SER && m.reglas[i].accion != ACC_DESVANECER) hay_extra = 1;
    }
    exigir(hay_torre && hay_mar, "No se leyeron torre y mar");
    exigir(hay_desvanecer && hay_causa && hay_extra, "No se leyeron las acciones del poema");
    ResultadoMundo r1, r2;
    exigir(ejecutar_mundo(&m, NULL, "", 0, &r1) == 0, "Escena fallida");
    exigir(ejecutar_mundo(&m, NULL, "", 0, &r2) == 0, "Escena fallida");
    exigir(strcmp(r1.hash_cuadros, r2.hash_cuadros) == 0 && strcmp(r1.hash_audio, r2.hash_audio) == 0,
           "La escena del poema no es determinista");
    Mundo m2;
    const char *otro = "Zurumbático el párpado respira.\n";
    exigir(analizar_mundo((const unsigned char *)otro, strlen(otro), &dic, &m2, &d) == 0,
           "Poema con palabras desconocidas rechazado");
    ResultadoMundo r3;
    exigir(ejecutar_mundo(&m2, NULL, "", 0, &r3) == 0, "Escena desconocida fallida");
    exigir(strcmp(r1.hash_cuadros, r3.hash_cuadros) != 0 && strcmp(r1.hash_audio, r3.hash_audio) != 0,
           "Poemas distintos deben dar escenas distintas");
    const char *rutas[] = {
        "ejemplos/sinte.prs", "ejemplos/marea.prs", "ejemplos/pasillo.prs",
        "ejemplos/escultura.prs", "ejemplos/web.prs"
    };
    for (int i = 0; i < 5; i++) {
        Buffer datos = {0};
        exigir(leer_archivo(rutas[i], &datos) == 0, rutas[i]);
        Mundo mp;
        if (analizar_mundo(datos.datos, datos.largo, &dic, &mp, &d)) {
            fprintf(stderr, "%s:%d:%d: %s: %s\n", rutas[i], d.linea, d.columna, d.codigo, d.ayuda);
            fallo(rutas[i]);
        }
        exigir(mp.cantidad_entidades > 0 && mp.cantidad_reglas > 0, rutas[i]);
        ResultadoMundo ra, rb;
        exigir(ejecutar_mundo(&mp, NULL, "", 0, &ra) == 0, rutas[i]);
        exigir(ejecutar_mundo(&mp, NULL, "", 0, &rb) == 0, rutas[i]);
        exigir(strcmp(ra.hash_cuadros, rb.hash_cuadros) == 0 && strcmp(ra.hash_audio, rb.hash_audio) == 0, rutas[i]);
        buffer_liberar(&datos);
    }
    char plantilla[] = "/tmp/prosodia-mundo-XXXXXX";
    char *dir = mkdtemp(plantilla);
    exigir(dir != NULL, "No se pudo crear carpeta temporal");
    ResultadoMundo rw;
    exigir(ejecutar_mundo(&m, dir, "benedetti", 1, &rw) == 0, "No se pudo escribir la escena");
    char ruta_ppm[512], ruta_wav[512];
    snprintf(ruta_ppm, sizeof ruta_ppm, "%s/benedetti/cuadro_000.ppm", dir);
    snprintf(ruta_wav, sizeof ruta_wav, "%s/benedetti/sonido.wav", dir);
    struct stat st;
    exigir(stat(ruta_ppm, &st) == 0 && st.st_size > 1000, "Falta el primer cuadro PPM");
    exigir(stat(ruta_wav, &st) == 0 && st.st_size > 1000, "Falta el sonido WAV");
    Buffer ppm = {0};
    exigir(leer_archivo(ruta_ppm, &ppm) == 0, "No se pudo leer el PPM");
    exigir(ppm.largo > 2 && ppm.datos[0] == 'P' && ppm.datos[1] == '6', "Formato PPM inválido");
    buffer_liberar(&ppm);
    const char *codigo_c =
        "int fib(int n) { if (n < 2) return n; return fib(n - 1) + fib(n - 2); }\n"
        "int main(void) { int v[3]; for (int i = 0; i < 3; i++) { v[i] = fib(i + 4); printf(\"%d \", v[i]); } return 0; }\n";
    Buffer poema = {0};
    exigir(importar_c_a_poema((const unsigned char *)codigo_c, strlen(codigo_c), &poema, &d) == 0,
           "No se pudo importar C como poema");
    buffer_poner(&poema, 0);
    exigir(strstr((char *)poema.datos, "espejo") != NULL || strstr((char *)poema.datos, "regreso") != NULL ||
           strstr((char *)poema.datos, "se llama a sí misma") != NULL ||
           strstr((char *)poema.datos, "repite el gesto") != NULL,
           "El poema no recoge el eco de la recursión");
    exigir(strstr((char *)poema.datos, "rueda") != NULL || strstr((char *)poema.datos, "lluvia") != NULL,
           "El poema no recoge el vaivén de la repetición");
    exigir(strstr((char *)poema.datos, "fib") == NULL && strstr((char *)poema.datos, "main") == NULL &&
           strstr((char *)poema.datos, "printf") == NULL && strstr((char *)poema.datos, "return") == NULL &&
           strstr((char *)poema.datos, "int") == NULL && strstr((char *)poema.datos, "Nace") == NULL &&
           strstr((char *)poema.datos, "Mientras") == NULL && strstr((char *)poema.datos, "Devuelve") == NULL,
           "El poema importado suena a código y no a poesía");
    for (const char *p = (const char *)poema.datos; *p; p++) {
        exigir(*p != '=' && *p != '{' && *p != '}' && *p != ';' && *p != '#' && *p != '/' &&
               !(*p >= '0' && *p <= '9'),
               "El poema importado conserva signos o cifras de código");
    }
    Mundo mc;
    exigir(analizar_mundo(poema.datos, poema.largo - 1, &dic, &mc, &d) == 0,
           "El poema importado de C no se puede ejecutar");
    ResultadoMundo rc;
    exigir(ejecutar_mundo(&mc, NULL, "", 0, &rc) == 0, "La escena importada de C falló");
    buffer_liberar(&poema);
    const char *codigo_completo =
        "int main(void) { int v[4]; for (int i = 0; i < 4; i++) { v[i] = i + 1; printf(\"%d\", v[i]); } return 0; }\n";
    Buffer poema_completo = {0};
    exigir(importar_c_a_poema((const unsigned char *)codigo_completo, strlen(codigo_completo),
                              &poema_completo, &d) == 0,
           "No se pudo importar C con todos los rasgos");
    buffer_poner(&poema_completo, 0);
    exigir(strstr((char *)poema_completo.datos, "rueda") != NULL || strstr((char *)poema_completo.datos, "lluvia") != NULL,
           "La importación perdió el rasgo de bucle");
    exigir(strstr((char *)poema_completo.datos, "jardín") != NULL || strstr((char *)poema_completo.datos, "casillas") != NULL,
           "La importación perdió el rasgo de arreglo");
    exigir(strstr((char *)poema_completo.datos, "mano cuenta") != NULL || strstr((char *)poema_completo.datos, "mar reparte") != NULL,
           "La importación perdió el rasgo de cuenta");
    exigir(strstr((char *)poema_completo.datos, "voz cruza") != NULL || strstr((char *)poema_completo.datos, "boca dice") != NULL,
           "La importación perdió el rasgo de salida");
    buffer_liberar(&poema_completo);
    const char *haiku = "Luz en el agua.\nUn pájaro cruza el cielo\ny el mundo calla.\n";
    Mundo mh;
    exigir(analizar_mundo((const unsigned char *)haiku, strlen(haiku), &dic, &mh, &d) == 0,
           "Haiku rechazado");
    for (int i = 0; i < mh.cantidad_entidades; i++) {
        exigir(strcmp(mh.entidades[i].palabra, "calla") != 0, "Verbo conjugado tomado como entidad");
    }
    int hay_sonar = 0;
    for (int i = 0; i < mh.cantidad_reglas; i++) if (mh.reglas[i].accion == ACC_SONAR) hay_sonar = 1;
    exigir(hay_sonar, "Verbo conjugado sin acción");
    const char *prosa =
        "La ciudad despierta con los ojos húmedos y un tren atraviesa la memoria de los barrios "
        "mientras deja atrás un rastro de luces amarillas sobre el andén vacío. "
        "Alguien escribe su nombre en el vidrio empañado, alguien recuerda una casa que ya no existe "
        "y conversa con la lluvia sin recibir respuesta alguna. "
        "Las persianas se levantan como párpados cansados y el pan huele a infancia en la esquina.\n";
    Mundo mp;
    exigir(analizar_mundo((const unsigned char *)prosa, strlen(prosa), &dic, &mp, &d) == 0,
           "Prosa poética rechazada");
    exigir(mp.versos >= 2 && mp.estrofas == 1, "La prosa larga no se dividió en versos");
    ResultadoMundo rp;
    exigir(ejecutar_mundo(&mp, NULL, "", 0, &rp) == 0, "Escena de prosa dividida falló");
    const char *prohibida = "FWFW\n";
    Mundo mu;
    exigir(analizar_mundo((const unsigned char *)prohibida, strlen(prohibida), &dic, &mu, &d) == 0 &&
           mu.cantidad_entidades == 0 && mu.cantidad_reglas == 0,
           "Palabra inexistente no debe generar nada");
    unsigned char *fb_vacio = malloc((size_t)ESCENA_ANCHO * ESCENA_ALTO * 3);
    unsigned char *pcm_vacio = malloc((size_t)mu.muestras * 2);
    exigir(fb_vacio && pcm_vacio, "Sin memoria para probar salida vacía");
    memset(fb_vacio, 123, (size_t)ESCENA_ANCHO * ESCENA_ALTO * 3);
    memset(pcm_vacio, 123, (size_t)mu.muestras * 2);
    exigir(escena_cuadro(&mu, 0, fb_vacio) == 0 && escena_audio(&mu, pcm_vacio) == 0,
           "Salida vacía falló");
    int vacio_limpio = 1;
    for (size_t i = 0; i < (size_t)ESCENA_ANCHO * ESCENA_ALTO * 3; i++) if (fb_vacio[i] != 0) vacio_limpio = 0;
    for (size_t i = 0; i < (size_t)mu.muestras * 2; i++) if (pcm_vacio[i] != 0) vacio_limpio = 0;
    exigir(vacio_limpio, "Palabra inexistente generó imagen o sonido");
    free(fb_vacio);
    free(pcm_vacio);
    static const char *conocidas[] = {
        "luz", "agua", "piedra", "fuego", "viento", "mar", "tierra", "flor", "arbol", "noche",
        "dia", "puerta", "ventana", "casa", "ciudad", "camino", "sombra", "cielo", "estrella", "luna",
        "sol", "tiempo", "memoria", "palabra", "voz", "canto", "silencio", "mundo", "vida", "muerte",
        "amor", "miedo", "dolor", "sueno", "rastro", "hoja", "bosque", "jardin", "rio", "marea",
        "ola", "nube", "lluvia", "nieve", "hielo", "cristal", "espejo", "reloj", "libro", "mesa",
        "silla", "copa", "vaso", "llave", "espada", "cruz", "tumba", "laberinto", "corriente", "fuente",
        "sangre", "lagrima", "llanto", "humo", "ceniza", "chispa", "faro", "raiz", "semilla", "planta",
        "rama", "rosa", "polvo", "arena", "alma", "recuerdo", "sonido", "verso", "poema", "nombre",
        "cabeza", "cara", "cuerpo", "brazo", "pierna", "pie", "dedo", "hueso", "piel", "pelo",
        "boca", "nariz", "oreja", "diente", "lengua", "mente", "corazon", "pecho", "espalda", "hombro",
        "rodilla", "cama", "pared", "techo", "suelo", "calle", "plaza", "parque", "campo", "montana",
        "valle", "pueblo", "aldea", "castillo", "palacio", "iglesia", "torre", "muro", "tejado", "escalera",
        "pasillo", "cuarto", "salon", "cocina", "selva", "desierto", "playa", "isla", "lago", "pozo",
        "senda", "puente", "barco", "vela", "ancla", "carta", "papel", "pluma", "tinta"
    };
    Buffer muchas = {0};
    size_t total_conocidas = sizeof conocidas / sizeof conocidas[0];
    for (size_t i = 0; i < total_conocidas; i++) {
        buffer_agregar(&muchas, conocidas[i], strlen(conocidas[i]));
        buffer_poner(&muchas, ' ');
    }
    buffer_poner(&muchas, '\n');
    Mundo mm;
    exigir(analizar_mundo(muchas.datos, muchas.largo, &dic, &mm, &d) == 0,
           "Poema con muchas entidades rechazado");
    exigir(mm.cantidad_entidades == MUNDO_MAX_ENTIDADES, "Tope de entidades incorrecto");
    ResultadoMundo rm;
    exigir(ejecutar_mundo(&mm, NULL, "", 0, &rm) == 0, "Escena con tope de entidades falló");
    buffer_liberar(&muchas);
    Buffer serial = {0};
    exigir(serializar_mundo(&m, &serial) == 0, "No se pudo serializar el mundo");
    Buffer corrupto = {0};
    buffer_agregar(&corrupto, serial.datos, serial.largo);
    corrupto.datos[corrupto.largo - sizeof(Mundo) + offsetof(Mundo, cuadros)] = 0xff;
    corrupto.datos[corrupto.largo - sizeof(Mundo) + offsetof(Mundo, cuadros) + 1] = 0xff;
    Mundo malo;
    exigir(deserializar_mundo(corrupto.datos, corrupto.largo, &malo) != 0, "Plan corrupto aceptado");
    buffer_liberar(&corrupto);
    buffer_liberar(&serial);
    const unsigned char raro[] = { 0xff, 0xfe, ' ', 'l', 'u', 'z', ' ', 'r', 'e', 's', 'p', 'i', 'r', 'a', '\n' };
    Mundo mr;
    exigir(analizar_mundo(raro, sizeof raro, &dic, &mr, &d) == 0, "UTF-8 inválido no debe romper");
    Buffer largo_poema = {0};
    for (int i = 0; i < 6000; i++) buffer_agregar(&largo_poema, "luz ", 4);
    buffer_agregar(&largo_poema, "\n", 1);
    Mundo ml;
    exigir(analizar_mundo(largo_poema.datos, largo_poema.largo, &dic, &ml, &d) == 0 && ml.palabras == 6000,
           "Poema largo truncado");
    buffer_liberar(&largo_poema);
    exigir(escena_cuadro(&m, 0, (unsigned char[192 * 108 * 3]){0}) == 0, "Cuadro directo falló");
    Buffer extremo = {0};
    buffer_agregar(&extremo, "La torre es ", 12);
    for (int i = 0; i < 200; i++) buffer_agregar(&extremo, "grande ", 7);
    buffer_agregar(&extremo, "\n", 1);
    Mundo mx;
    exigir(analizar_mundo(extremo.datos, extremo.largo, &dic, &mx, &d) == 0, "Poema extremo inválido");
    exigir(mx.cantidad_entidades > 0 && mx.entidades[0].tam <= 3.0 && mx.entidades[0].tam >= 0.05,
           "Tamaño de entidad sin tope");
    ResultadoMundo rx;
    exigir(ejecutar_mundo(&mx, NULL, "", 0, &rx) == 0, "Escena extrema falló");
    Buffer sx = {0};
    exigir(serializar_mundo(&mx, &sx) == 0, "Serialización extrema falló");
    Mundo mxd;
    exigir(deserializar_mundo(sx.datos, sx.largo, &mxd) == 0, "Plan extremo rechazado");
    buffer_liberar(&sx);
    buffer_liberar(&extremo);
    liberar_diccionario(&dic);
    printf("Mundo poético: Benedetti, entradas raras, plan corrupto y ejemplo C deterministas.\n");
    fflush(stdout);
}

static int lanzar_ejecutable(const char *ruta, char *const argv[], const char *salida, int sdl_dummy) {
    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        if (salida) {
            int fd = open(salida, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd < 0) _exit(126);
            dup2(fd, STDOUT_FILENO);
            dup2(fd, STDERR_FILENO);
            if (fd > 2) close(fd);
        }
        if (sdl_dummy) {
            setenv("SDL_VIDEODRIVER", "dummy", 1);
            setenv("SDL_AUDIODRIVER", "dummy", 1);
        }
        execv(ruta, argv);
        _exit(127);
    }
    int estado = 0;
    while (waitpid(pid, &estado, 0) < 0) {
        if (errno != EINTR) return -1;
    }
    if (WIFEXITED(estado)) return WEXITSTATUS(estado);
    return 128 + WTERMSIG(estado);
}

static void probar_proceso(void) {
    char ruta[] = "/tmp/prosodia-proceso-XXXXXX";
    int fd = mkstemp(ruta);
    exigir(fd >= 0, "No se pudo crear script temporal");
    const char script[] =
        "#!/bin/sh\n"
        "dd if=/dev/zero bs=1024 count=200 2>/dev/null\n"
        "dd if=/dev/zero bs=1024 count=200 >&2 2>/dev/null\n"
        "exit 0\n";
    size_t largo = sizeof script - 1, escrito = 0;
    while (escrito < largo) {
        ssize_t n = write(fd, script + escrito, largo - escrito);
        if (n <= 0) fallo("No se pudo escribir script temporal");
        escrito += (size_t)n;
    }
    exigir(fchmod(fd, 0700) == 0, "No se pudo marcar script temporal");
    close(fd);
    Buffer out = {0}, err = {0};
    int estado = 0;
    exigir(ejecutar_proceso(ruta, NULL, 0, &out, &err, &estado) == 0 && estado == 0,
           "Proceso concurrente falló");
    exigir(out.largo >= 200 * 1024 && err.largo >= 200 * 1024,
           "Proceso concurrente perdió salida o error");
    unlink(ruta);
    buffer_liberar(&out);
    buffer_liberar(&err);
}

static void probar_autonomo(void) {
    char plantilla[] = "/tmp/prosodia-auto-XXXXXX";
    char *dir = mkdtemp(plantilla);
    exigir(dir != NULL, "No se pudo crear carpeta temporal de ejecutable");
    char exe[512], out[512], log1[512], log2[512], logh[512], logoff[512], tamper[512], logt[512], logw[512], logj[512];
    snprintf(exe, sizeof exe, "%s/torre_auto", dir);
    snprintf(out, sizeof out, "%s/escena", dir);
    snprintf(log1, sizeof log1, "%s/juego1.log", dir);
    snprintf(log2, sizeof log2, "%s/juego2.log", dir);
    snprintf(logh, sizeof logh, "%s/huella.log", dir);
    snprintf(logoff, sizeof logoff, "%s/offline.log", dir);
    snprintf(tamper, sizeof tamper, "%s/tamper", dir);
    snprintf(logt, sizeof logt, "%s/tamper.log", dir);
    snprintf(logw, sizeof logw, "%s/ventana.log", dir);
    snprintf(logj, sizeof logj, "%s/juego_ventana.log", dir);
    char *argv_compilar[] = { "./prosodia", "compilar", "ejemplos/torre.prs", "--salida", exe, NULL };
    exigir(lanzar_ejecutable("./prosodia", argv_compilar, NULL, 0) == 0, "No se pudo compilar ejecutable autónomo");
    char *argv_malo[] = { exe, "--ver", NULL };
    exigir(lanzar_ejecutable(exe, argv_malo, logt, 0) == 2, "Opción desconocida debe fallar sin abrir ventana");
    Buffer bin = {0};
    exigir(leer_archivo(exe, &bin) == 0 && bin.largo > 32, "No se pudo leer ejecutable autónomo");
    bin.datos[bin.largo - 1] ^= 0x5a;
    exigir(escribir_archivo_atomico(tamper, bin.datos, bin.largo, 0755) == 0, "No se pudo crear ejecutable alterado");
    buffer_liberar(&bin);
    char *argv_tamper[] = { tamper, "--version", NULL };
    exigir(lanzar_ejecutable(tamper, argv_tamper, logt, 0) != 0, "Plan embebido alterado debe rechazarse");
    char *argv_offline[] = { exe, "--offline", out, NULL };
    exigir(lanzar_ejecutable(exe, argv_offline, logoff, 0) == 0, "Falló el ejecutable autónomo");
    char ruta_ppm[1024], ruta_wav[1024];
    snprintf(ruta_ppm, sizeof ruta_ppm, "%s/escena/cuadro_000.ppm", out);
    snprintf(ruta_wav, sizeof ruta_wav, "%s/escena/sonido.wav", out);
    struct stat st;
    exigir(stat(ruta_ppm, &st) == 0 && st.st_size > 1000, "Ejecutable autónomo sin PPM");
    exigir(stat(ruta_wav, &st) == 0 && st.st_size > 1000, "Ejecutable autónomo sin WAV");
    char *argv_log1[] = { exe, "--juego-prueba", NULL };
    char *argv_log2[] = { exe, "--juego-prueba", NULL };
    exigir(lanzar_ejecutable(exe, argv_log1, log1, 0) == 0, "Falló juego-prueba 1");
    exigir(lanzar_ejecutable(exe, argv_log2, log2, 0) == 0, "Falló juego-prueba 2");
    Buffer b1 = {0}, b2 = {0};
    exigir(leer_archivo(log1, &b1) == 0 && leer_archivo(log2, &b2) == 0, "No se leyó salida de juego");
    exigir(b1.largo == b2.largo && memcmp(b1.datos, b2.datos, b1.largo) == 0, "Juego no determinista");
    exigir(strstr((char *)b1.datos, "recogidos=") != NULL, "Juego sin recuento");
    buffer_liberar(&b1); buffer_liberar(&b2);
    char *argv_ventana[] = { exe, "--ventana-prueba", NULL };
    int codigo_ventana = lanzar_ejecutable(exe, argv_ventana, logw, 1);
    if (codigo_ventana != 0) {
        Buffer lw = {0};
        exigir(leer_archivo(logw, &lw) == 0 && strstr((char *)lw.datos, "sin SDL2") != NULL,
               "Ventana SDL no arrancó en modo prueba");
        buffer_liberar(&lw);
    }
    char *argv_juego_ventana[] = { exe, "--juego-ventana-prueba", NULL };
    int codigo_juego = lanzar_ejecutable(exe, argv_juego_ventana, logj, 1);
    if (codigo_juego != 0) {
        Buffer lj = {0};
        exigir(leer_archivo(logj, &lj) == 0 && strstr((char *)lj.datos, "sin SDL2") != NULL,
               "Juego SDL no arrancó en modo prueba");
        buffer_liberar(&lj);
    }
    unsigned char guion[] = { 1, 2, 3, 4, '\n' };
    Buffer resultado = {0}, error = {0};
    int estado = 0;
    exigir(ejecutar_proceso("binarios/interprete_plan", guion, sizeof guion, &resultado, &error, &estado) == 0 && estado == 0,
           "No se ejecutó el intérprete Prosodia");
    exigir(resultado.largo == 8 && resultado.datos[0] == 6 && resultado.datos[1] == 0,
           "El intérprete Prosodia dio un resultado incorrecto");
    buffer_liberar(&resultado); buffer_liberar(&error);
    char *argv_huella[] = { "./prosodia", "huella", "ejemplos/torre.prs", NULL };
    exigir(lanzar_ejecutable("./prosodia", argv_huella, logh, 0) == 0, "No se ejecutó huella Prosodia");
    Buffer bh = {0};
    exigir(leer_archivo(logh, &bh) == 0 && strstr((char *)bh.datos, "Huella Prosodia") != NULL, "Huella Prosodia vacía");
    buffer_liberar(&bh);
    char *argv_ver[] = { "./prosodia", "--version", NULL };
    char logv[512];
    snprintf(logv, sizeof logv, "%s/version.log", dir);
    exigir(lanzar_ejecutable("./prosodia", argv_ver, logv, 0) == 0, "Prosodia sin --version");
    Buffer bv = {0};
    exigir(leer_archivo(logv, &bv) == 0 && strstr((char *)bv.datos, "Prosodia 1.0.0") != NULL, "Versión incorrecta");
    buffer_liberar(&bv);
    printf("Autónomo: ELF embebido, offline, ventana SDL, juego determinista e intérprete Prosodia.\n");
    fflush(stdout);
}

int main(void) {
    char raiz[PATH_MAX];
    obtener_raiz(raiz, sizeof raiz);
    if (chdir(raiz)) fallo("No se pudo cambiar a la raíz del repositorio");
    Vocabulario v;
    if (cargar_vocabulario(".", &v)) fallo("No se pudo cargar el vocabulario");
    probar_lexico();
    probar_mundo();
    probar_proceso();
    probar_autonomo();
    probar_casos("validos", 1, &v);
    probar_casos("invalidos", 0, &v);
    probar_determinismo(&v);
    probar_limite();

    Buffer base = {0};
    if (leer_archivo("ejemplos/ronda.prs", &base)) fallo("No se pudo leer la base de mutaciones");
    Difusor difusor;
    difusor_iniciar(&difusor, 42);
    long rechazos = 0;
    int mutaciones = 10000;
    const char *env_mutaciones = getenv("PROSODIA_MUTACIONES");
    if (env_mutaciones && env_mutaciones[0]) {
        int valor = atoi(env_mutaciones);
        if (valor > 0 && valor <= 10000) mutaciones = valor;
    }
    for (int i = 0; i < mutaciones; i++) {
        Buffer mutado = {0};
        difusor_mutar(&difusor, i, base.datos, base.largo, &mutado);
        Resultado r;
        comparar_compiladores(mutado.datos, mutado.largo, &r);
        liberar_resultado(&r);
        Buffer fuente = {0};
        Diagnostico d;
        memset(&d, 0, sizeof d);
        if (verificar(mutado.datos, mutado.largo, &v, &fuente, &d)) {
            rechazos++;
        } else {
            Resultado normalizado;
            comparar_compiladores(fuente.datos, fuente.largo, &normalizado);
            exigir(normalizado.estado == 0, "Fuente normalizada rechazada");
            liberar_resultado(&normalizado);
        }
        buffer_liberar(&fuente);
        buffer_liberar(&mutado);
    }
    buffer_liberar(&base);
    printf("Mutaciones: %d · Rechazos de consola: %ld · Fallos de proceso: 0 · Divergencias: 0\n", mutaciones, rechazos);
    fflush(stdout);
    probar_wasm();
    liberar_vocabulario(&v);
    return 0;
}
