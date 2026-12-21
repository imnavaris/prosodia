#ifndef PROSODIA_MUNDO_H
#define PROSODIA_MUNDO_H

#include "funciones.h"
#include "lengua.h"

#define MUNDO_MAX_ENTIDADES 64
#define MUNDO_MAX_REGLAS 192

enum {
    FORMA_TORRE = 0, FORMA_OLA, FORMA_LUZ, FORMA_ARBOL,
    FORMA_NUBE, FORMA_ANILLO, FORMA_CRISTAL, FORMA_TOTAL
};

enum {
    ACC_NINGUNA = 0, ACC_DESVANECER, ACC_NACER, ACC_MOVER, ACC_ONDULAR,
    ACC_BRILLAR, ACC_SONAR, ACC_UNIR, ACC_SEPARAR, ACC_TRANSFORMAR,
    ACC_PENSAR, ACC_CAUSAR, ACC_SER, ACC_TOTAL
};

typedef struct {
    char palabra[80];
    char lema[80];
    int forma;
    int dominio;
    double x, y, z;
    double tam;
    double color[3];
    double vida;
    double carga;
    double fase;
    double brillo;
    double velocidad;
    double caos;
    double armonia;
    double movimiento;
    int semilla;
} EntidadMundo;

typedef struct {
    int accion;
    int entidad;
    int objetivo;
    int causa_de;
    double fuerza;
    double extension;
    int frecuencia;
} ReglaMundo;

typedef struct {
    EntidadMundo entidades[MUNDO_MAX_ENTIDADES];
    int cantidad_entidades;
    ReglaMundo reglas[MUNDO_MAX_REGLAS];
    int cantidad_reglas;
    int versos;
    int estrofas;
    int palabras;
    int silabas;
    int cuadros;
    int muestras;
    int semilla;
    char hash[65];
} Mundo;

typedef struct {
    int cuadros;
    int muestras;
    int ancho;
    int alto;
    char hash_cuadros[65];
    char hash_audio[65];
} ResultadoMundo;

int analizar_mundo(const unsigned char *datos, size_t largo, const Diccionario *dic, Mundo *m, Diagnostico *d);
void describir_mundo(const Mundo *m, Buffer *salida);
int ejecutar_mundo(const Mundo *m, const char *carpeta, const char *nombre, int escribir, ResultadoMundo *r);
int importar_c_a_poema(const unsigned char *datos, size_t largo, Buffer *poema, Diagnostico *d);
int serializar_mundo(const Mundo *m, Buffer *salida);
int deserializar_mundo(const unsigned char *datos, size_t largo, Mundo *m);
int escena_cuadro(const Mundo *m, int cuadro, unsigned char *fb);
int escena_cuadro_tiempo(const Mundo *m, double t, unsigned char *fb);
int escena_audio(const Mundo *m, unsigned char *pcm);
int escena_audio_tramo(const Mundo *m, unsigned char *pcm, int muestras, double inicio);
extern const int ESCENA_ANCHO;
extern const int ESCENA_ALTO;

#endif
