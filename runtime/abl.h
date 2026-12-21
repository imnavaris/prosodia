#ifndef PROSODIA_ABL_H
#define PROSODIA_ABL_H

#include <stddef.h>
#include <stdint.h>

long rt_escribir(long fd, const void *datos, size_t largo);
long rt_leer(long fd, void *datos, size_t largo);
long rt_abrir(const char *ruta, long banderas);
long rt_cerrar(long fd);
long rt_leer_archivo(const char *ruta, void *destino, size_t largo);
long rt_escribir_archivo(const char *ruta, const void *datos, size_t largo);
void *rt_memoria(size_t largo);
void rt_salir(long codigo);

#endif
