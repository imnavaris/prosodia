#ifndef PROSODIA_LENGUA_H
#define PROSODIA_LENGUA_H

#include "funciones.h"

#define LEXICO_MAGIA "LEX2"

typedef struct {
    unsigned char *blob;
    size_t largo;
    size_t mapeado;
    uint32_t cantidad;
    uint32_t *tabla;
    uint32_t capacidad_tabla;
    const unsigned char *registros;
} Diccionario;

typedef struct {
    char superficie[80];
    char lema[80];
    char categoria[24];
    char dominio[16];
    char genero[16];
    char numero[16];
    char persona[12];
    char tiempo[16];
    char modo[16];
    char acento[16];
    int linea, columna;
    int silabas, tonica;
    int conocida;
    int es_vocal_final;
    int empieza_vocal;
    int familia_consonante;
} Morfema;

int cargar_diccionario(const char *raiz, Diccionario *d);
void liberar_diccionario(Diccionario *d);
int silabear(const char *palabra, int *silabas, int *tonica);
void analizar_morfema(const Diccionario *d, const char *palabra, int linea, int columna, Morfema *m);

#endif
