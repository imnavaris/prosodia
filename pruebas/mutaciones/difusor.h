#ifndef PROSODIA_DIFUSOR_H
#define PROSODIA_DIFUSOR_H

#include "../../consola/funciones.h"

typedef struct {
    uint64_t estado;
} Difusor;

void difusor_iniciar(Difusor *d, uint64_t semilla);
void difusor_mutar(Difusor *d, int indice, const unsigned char *fuente, size_t largo, Buffer *salida);

#endif
