#ifndef PROSODIA_FUNCIONES_H
#define PROSODIA_FUNCIONES_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    unsigned char *datos;
    size_t largo;
    size_t capacidad;
} Buffer;

typedef struct {
    char codigo[16];
    int linea;
    int columna;
    char ayuda[256];
} Diagnostico;

typedef struct {
    char *versos[64];
    int cantidad;
    char *palabras[1024];
    char *simples[1024];
    int cantidad_palabras;
} Vocabulario;

int buffer_reservar(Buffer *b, size_t extra);
int buffer_agregar(Buffer *b, const void *datos, size_t largo);
int buffer_poner(Buffer *b, unsigned char valor);
void buffer_liberar(Buffer *b);

int leer_archivo(const char *ruta, Buffer *salida);
int escribir_archivo_atomico(const char *ruta, const void *datos, size_t largo, int modo);

int cargar_vocabulario(const char *raiz, Vocabulario *v);
void liberar_vocabulario(Vocabulario *v);

int normalizar_nfc(const unsigned char *datos, size_t largo, Buffer *salida, Diagnostico *d);
int validar_ortografia(const unsigned char *texto, size_t largo, const Vocabulario *v, Diagnostico *d);
int verificar(const unsigned char *datos, size_t largo, const Vocabulario *v, Buffer *fuente, Diagnostico *d);

int traducir_nativo(const unsigned char *fuente, size_t largo, const char *raiz, Buffer *salida, Diagnostico *d);
int ejecutar_proceso(const char *programa, const unsigned char *entrada, size_t largo_entrada,
                     Buffer *salida, Buffer *error, int *estado_salida);
int emitir_wasm(const unsigned char *datos, size_t largo, const Vocabulario *v, const char *raiz, Buffer *salida, Diagnostico *d);
int traducir_formato(const unsigned char *datos, size_t largo, const Vocabulario *v, const char *raiz, int wasm, Buffer *salida, Diagnostico *d);

void sha256_hex(const unsigned char *datos, size_t largo, char destino[65]);
uint64_t fnv64(const unsigned char *datos, size_t largo);
uint32_t cp_minuscula(uint32_t cp);
char cp_plegar(uint32_t cp);

#endif
