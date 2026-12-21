#include "difusor.h"

#include <string.h>

void difusor_iniciar(Difusor *d, uint64_t semilla) {
    d->estado = semilla ? semilla : 1;
}

static uint64_t siguiente(Difusor *d) {
    uint64_t x = d->estado;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    d->estado = x;
    return x * 2685821657736338717ULL;
}

static size_t azar(Difusor *d, size_t limite) {
    if (limite <= 1) return 0;
    return (size_t)(siguiente(d) % (uint64_t)limite);
}

static void copiar_prefijo(Buffer *salida, const unsigned char *fuente, size_t largo) {
    buffer_agregar(salida, fuente, largo);
}

static void insertar_cadena(Difusor *d, const unsigned char *fuente, size_t largo, Buffer *salida,
                            const unsigned char *cadena, size_t largo_cadena) {
    size_t punto = azar(d, largo + 1);
    buffer_agregar(salida, fuente, punto);
    buffer_agregar(salida, cadena, largo_cadena);
    buffer_agregar(salida, fuente + punto, largo - punto);
}

void difusor_mutar(Difusor *d, int indice, const unsigned char *fuente, size_t largo, Buffer *salida) {
    int caso = indice % 10;
    if (caso == 0) {
        size_t punto = azar(d, largo);
        unsigned char cambiado = (unsigned char)azar(d, 256);
        buffer_agregar(salida, fuente, punto);
        buffer_poner(salida, cambiado);
        buffer_agregar(salida, fuente + punto + 1, largo - punto - 1);
    } else if (caso == 1) {
        size_t punto = azar(d, largo + 1);
        copiar_prefijo(salida, fuente, punto);
    } else if (caso == 2) {
        static const unsigned char marcas[][4] = {
            {0xcc, 0x81, 0, 0}, {0xcc, 0x83, 0, 0}, {0xcc, 0x88, 0, 0}, {0xcc, 0x81, 0xcc, 0x81}
        };
        static const size_t largos[] = {2, 2, 2, 4};
        size_t cual = azar(d, 4);
        insertar_cadena(d, fuente, largo, salida, marcas[cual], largos[cual]);
    } else if (caso == 3) {
        static const unsigned char signos[][4] = {
            {0xc2, 0xbf, 0, 0}, {0xc2, 0xa1, 0, 0}, {0xc2, 0xbb, 0, 0}, {0xc2, 0xab, 0, 0},
            {0x2e, 0x2e, 0x2e, 0}, {0x3f, 0x3f, 0, 0}, {0x21, 0x21, 0, 0}, {0xe2, 0x80, 0x94, 0},
            {0x2e, 0x2e, 0, 0}
        };
        static const size_t largos[] = {2, 2, 2, 2, 3, 2, 2, 3, 2};
        size_t cual = azar(d, 9);
        insertar_cadena(d, fuente, largo, salida, signos[cual], largos[cual]);
    } else if (caso == 4) {
        if (indice == 4) return;
        size_t cuantos = 1 + azar(d, 89);
        for (size_t i = 0; i < cuantos; i++) buffer_poner(salida, (unsigned char)azar(d, 256));
    } else if (caso == 5) {
        insertar_cadena(d, fuente, largo, salida, (const unsigned char *)"\x00", 1);
    } else if (caso == 6) {
        size_t punto = azar(d, largo);
        size_t borrar = 1 + azar(d, 13);
        if (borrar > largo - punto) borrar = largo - punto;
        buffer_agregar(salida, fuente, punto);
        buffer_agregar(salida, fuente + punto + borrar, largo - punto - borrar);
    } else if (caso == 7) {
        static const unsigned char agudas[][4] = {
            {0xc3, 0xa1, 0, 0}, {0xc3, 0xa9, 0, 0}, {0xc3, 0xad, 0, 0}, {0xc3, 0xb3, 0, 0},
            {0xc3, 0xba, 0, 0}, {0xc3, 0xbc, 0, 0}, {0xc3, 0xb1, 0, 0}
        };
        static const unsigned char descompuestas[][4] = {
            {'a', 0xcc, 0x81, 0}, {'e', 0xcc, 0x81, 0}, {'i', 0xcc, 0x81, 0}, {'o', 0xcc, 0x81, 0},
            {'u', 0xcc, 0x81, 0}, {'u', 0xcc, 0x88, 0}, {'n', 0xcc, 0x83, 0}
        };
        int encontrado = -1;
        size_t posicion = 0;
        for (size_t i = 0; i + 1 < largo; i++) {
            for (int k = 0; k < 7; k++) {
                if (fuente[i] == agudas[k][0] && fuente[i + 1] == agudas[k][1]) {
                    encontrado = k;
                    posicion = i;
                    break;
                }
            }
            if (encontrado >= 0) break;
        }
        size_t corte = azar(d, largo + 1);
        buffer_agregar(salida, fuente, corte);
        if (encontrado >= 0 && corte == posicion) {
            buffer_agregar(salida, descompuestas[encontrado], 3);
            buffer_agregar(salida, fuente + posicion + 2, largo - posicion - 2);
        } else {
            buffer_agregar(salida, fuente + corte, largo - corte);
        }
    } else if (caso == 8) {
        insertar_cadena(d, fuente, largo, salida, (const unsigned char *)"\r\n", 2);
    } else {
        size_t punto = azar(d, largo + 1);
        unsigned char valor = (unsigned char)(192 + azar(d, 64));
        buffer_agregar(salida, fuente, punto);
        buffer_poner(salida, valor);
        buffer_agregar(salida, fuente + punto, largo - punto);
    }
}
