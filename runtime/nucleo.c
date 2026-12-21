#include "abl.h"

static long sys3(long n, long a, long b, long c) {
    long r;
    register long r10 __asm__("r10") = 0;
    __asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10) : "rcx", "r11", "memory");
    return r;
}

long rt_escribir(long fd, const void *datos, size_t largo) {
    return sys3(1, fd, (long)datos, (long)largo);
}

long rt_leer(long fd, void *datos, size_t largo) {
    return sys3(0, fd, (long)datos, (long)largo);
}

long rt_abrir(const char *ruta, long banderas) {
    return sys3(2, (long)ruta, banderas, 0644);
}

long rt_cerrar(long fd) {
    return sys3(3, fd, 0, 0);
}

long rt_leer_archivo(const char *ruta, void *destino, size_t largo) {
    long fd = rt_abrir(ruta, 0);
    if (fd < 0) return -1;
    long r = rt_leer(fd, destino, largo);
    rt_cerrar(fd);
    return r;
}

long rt_escribir_archivo(const char *ruta, const void *datos, size_t largo) {
    long fd = sys3(2, (long)ruta, 577, 0755);
    if (fd < 0) return -1;
    long r = rt_escribir(fd, datos, largo);
    rt_cerrar(fd);
    return r;
}

void *rt_memoria(size_t largo) {
    static unsigned char zona[64 * 1024 * 1024];
    static size_t usado;
    if (largo > sizeof(zona) - usado) return 0;
    void *p = zona + usado;
    usado += (largo + 15) & ~(size_t)15;
    return p;
}

void rt_salir(long codigo) {
    sys3(60, codigo, 0, 0);
    for (;;) {}
}
