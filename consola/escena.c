#include "mundo.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#define ANCHO 192
#define ALTO 108
const int ESCENA_ANCHO = ANCHO;
const int ESCENA_ALTO = ALTO;
#define PI 3.14159265358979323846

typedef struct {
    double x, y, z;
    double tam;
    double vida;
    double luz;
    double extension;
    double erosion;
    double lobs;
    double fase;
    double color[3];
    double vel;
    double progreso;
    double caos;
    double armonia;
    double brillo;
    double movimiento;
    int accion;
} Estado;

typedef struct {
    int accion;
    int entidad;
    int objetivo;
    int causa_de;
    double fuerza;
    double extension;
    int frecuencia;
    double vel;
} ReglaE;

static double limitar(double v, double a, double b) {
    if (v < a) return a;
    if (v > b) return b;
    return v;
}

static double fraccion(double v) {
    return v - floor(v);
}

static void sumar_pixel(unsigned char *fb, int x, int y, double r, double g, double b, double a) {
    if (x < 0 || y < 0 || x >= ANCHO || y >= ALTO || a <= 0) return;
    unsigned char *p = fb + ((size_t)y * ANCHO + (size_t)x) * 3;
    p[0] = (unsigned char)limitar(p[0] + r * a, 0, 255);
    p[1] = (unsigned char)limitar(p[1] + g * a, 0, 255);
    p[2] = (unsigned char)limitar(p[2] + b * a, 0, 255);
}

static double ruido(uint64_t x) {
    x ^= x >> 33;
    x *= 0xff51afd7ed558ccdULL;
    x ^= x >> 33;
    x *= 0xc4ceb9fe1a85ec53ULL;
    x ^= x >> 33;
    return (double)(x & 0xffffff) / 8388607.5 - 1.0;
}

static double azar_particula(int semilla, int i, int sal) {
    return ruido((uint64_t)(unsigned)semilla * 0x9e3779b97f4a7c15ULL +
                 (uint64_t)i * 0xbf58476d1ce4e5b9ULL + (uint64_t)sal * 0x94d049bb133111ebULL);
}

static void hsv_local(double h, double s, double v, double *r, double *g, double *b) {
    h = fraccion(h);
    double sector = h * 6.0;
    int i = (int)floor(sector);
    double f = sector - i;
    double p = v * (1.0 - s);
    double q = v * (1.0 - s * f);
    double t = v * (1.0 - s * (1.0 - f));
    double rr = v, gg = t, bb = p;
    switch (i % 6) {
        case 0: rr = v; gg = t; bb = p; break;
        case 1: rr = q; gg = v; bb = p; break;
        case 2: rr = p; gg = v; bb = t; break;
        case 3: rr = p; gg = q; bb = v; break;
        case 4: rr = t; gg = p; bb = v; break;
        default: rr = v; gg = p; bb = q; break;
    }
    *r = limitar(rr * 255.0, 0, 255);
    *g = limitar(gg * 255.0, 0, 255);
    *b = limitar(bb * 255.0, 0, 255);
}

static void rgb_a_hsv(double r, double g, double b, double *h, double *s, double *v) {
    r /= 255.0; g /= 255.0; b /= 255.0;
    double maxv = r > g ? (r > b ? r : b) : (g > b ? g : b);
    double minv = r < g ? (r < b ? r : b) : (g < b ? g : b);
    *v = maxv;
    double d = maxv - minv;
    if (maxv <= 0.0001 || d <= 0.0001) { *h = 0; *s = 0; return; }
    *s = d / maxv;
    if (maxv == r) *h = ((g - b) / d) / 6.0;
    else if (maxv == g) *h = (2.0 + (b - r) / d) / 6.0;
    else *h = (4.0 + (r - g) / d) / 6.0;
    if (*h < 0) *h += 1.0;
}

static void paleta_entidad(const Estado *s, double t, double giro, double *r, double *g, double *b) {
    double h, sat, val;
    rgb_a_hsv(s->color[0], s->color[1], s->color[2], &h, &sat, &val);
    double fase = s->fase;
    h = fraccion(h + giro + 0.045 * sin(t * 0.13 * s->vel + fase) +
                 0.018 * sin(t * 0.37 * s->caos + fase * 2.0));
    sat = limitar(sat * (0.55 + 0.35 * s->caos) + 0.1, 0.12, 1.0);
    val = limitar(val * (0.38 + 0.42 * s->brillo + 0.12 * sin(t * 0.21 * s->vel + fase)), 0.04, 1.0);
    hsv_local(h, sat, val, r, g, b);
}

static void dibujar_linea_aditiva(unsigned char *fb, double x0, double y0, double x1, double y1,
                                  double r, double g, double b, double a) {
    double dx = x1 - x0, dy = y1 - y0;
    double pasos = fabs(dx) > fabs(dy) ? fabs(dx) : fabs(dy);
    if (pasos < 1) pasos = 1;
    if (pasos > 300) pasos = 300;
    double inc = 1.0 / pasos;
    for (double u = 0; u <= 1.0; u += inc) {
        sumar_pixel(fb, (int)(x0 + dx * u), (int)(y0 + dy * u), r, g, b, a);
    }
}

static void dibujar_punto(unsigned char *fb, double cx, double cy, double radio,
                          double r, double g, double b, double a) {
    int R = (int)radio + 1;
    if (R > 10) R = 10;
    for (int dy = -R; dy <= R; dy++) {
        for (int dx = -R; dx <= R; dx++) {
            double d = sqrt((double)dx * dx + (double)dy * dy);
            if (d > radio + 0.8) continue;
            double k = 1.0 - d / (radio + 1.0);
            sumar_pixel(fb, (int)cx + dx, (int)cy + dy, r, g, b, a * k * k);
        }
    }
}

static void dibujar_brillo(unsigned char *fb, double cx, double cy, double radio,
                           double r, double g, double b, double a) {
    if (radio > 42) radio = 42;
    int rx = (int)radio + 1;
    for (int dy = -rx; dy <= rx; dy++) {
        for (int dx = -rx; dx <= rx; dx++) {
            double d = sqrt((double)dx * dx + (double)dy * dy) / (radio + 0.001);
            if (d >= 1) continue;
            double k = (1 - d) * (1 - d) * a;
            sumar_pixel(fb, (int)cx + dx, (int)cy + dy, r, g, b, k);
        }
    }
}

static void cap_campo(unsigned char *fb, double cx, double cy, double tam, const Estado *s,
                      double r, double g, double b, double alpha, int seed, double t, double peso) {
    int lineas = 5 + (seed & 3);
    for (int l = 0; l < lineas; l++) {
        double off = ((double)l - (lineas - 1) * 0.5) * tam * 0.16;
        double px = 0, py = 0;
        int pasos = 28;
        for (int i = 0; i <= pasos; i++) {
            double u = (double)i / pasos;
            double ancho = tam * (2.2 + 0.8 * sin(seed * 0.13 + l));
            double xx = cx + (u - 0.5) * ancho;
            double yy = cy + off +
                        sin(u * (3.0 + (seed % 5)) * PI * 2.0 + t * (0.55 + 0.12 * l) * s->vel + s->fase + l * 0.8) *
                            tam * 0.14 * (0.5 + 0.5 * s->movimiento) +
                        cos(u * 9.0 * PI + t * 0.4 + l) * tam * 0.045 * (1.0 + s->caos);
            if (i) dibujar_linea_aditiva(fb, px, py, xx, yy, r, g, b, alpha * 0.16 * peso);
            px = xx; py = yy;
        }
    }
}

static void cap_enjambre(unsigned char *fb, double cx, double cy, double tam, const Estado *s,
                         double r, double g, double b, double alpha, int seed, double t, double peso) {
    int n = 14 + (seed % 18) + (int)(s->movimiento * 4.0);
    if (n > 42) n = 42;
    double px_ant = 0, py_ant = 0;
    for (int k = 0; k < n; k++) {
        double fk = (double)k;
        double ang = fk * 2.39996323 + t * (0.25 + 0.2 * s->vel) * (0.6 + 0.4 * sin(fk * 0.7 + s->fase)) + s->fase;
        double dist = tam * (0.22 + 0.58 * fraccion(sin(fk * 12.9898 + seed * 0.001) * 43758.5453)) *
                      (0.78 + 0.28 * sin(t * 0.7 * s->vel + fk * 1.3 + s->fase));
        double xx = cx + cos(ang) * dist * (1.15 + 0.35 * sin(t * 0.31 + fk)) +
                    sin(t * 0.8 + fk * 2.1 + s->fase) * tam * 0.12 * s->caos;
        double yy = cy + sin(ang) * dist * (0.85 + 0.28 * cos(t * 0.37 + fk)) +
                    cos(t * 0.73 + fk * 1.7 + s->fase) * tam * 0.12 * s->caos;
        double rad = 0.7 + 1.5 * fraccion(sin(fk * 7.13 + seed * 0.01) * 999.3);
        dibujar_punto(fb, xx, yy, rad, r, g, b, alpha * 0.55 * peso);
        if (k && (k % 3 == 0)) dibujar_linea_aditiva(fb, px_ant, py_ant, xx, yy, r, g, b, alpha * 0.12 * peso);
        px_ant = xx; py_ant = yy;
    }
}

static void cap_filamentos(unsigned char *fb, double cx, double cy, double tam, const Estado *s,
                           double r, double g, double b, double alpha, int seed, double t, double peso) {
    int hilos = 3 + (seed % 4);
    for (int h = 0; h < hilos; h++) {
        double px = 0, py = 0;
        int pasos = 22;
        double arm = 0.8 + 0.25 * sin(seed * 0.17 + h * 1.7);
        for (int i = 0; i <= pasos; i++) {
            double u = ((double)i / pasos) * 2.0 - 1.0;
            double xx = cx + u * tam * (1.25 + 0.4 * arm) +
                        sin(u * 7.0 + t * 0.55 * s->vel + s->fase + h) * tam * 0.18 * (0.5 + s->caos);
            double yy = cy + sin(u * (2.3 + h * 0.45) * PI + t * 0.8 * s->vel + s->fase + h * 1.1) *
                               tam * (0.28 + 0.18 * arm) * (0.6 + 0.4 * s->movimiento) +
                        cos(u * 11.0 + t * 0.43 + h) * tam * 0.07 * s->caos;
            if (i) {
                double rr = limitar(r + 35 * sin(u * 3 + h + t * 0.2), 0, 255);
                double gg = limitar(g + 30 * sin(u * 4 + h + t * 0.17), 0, 255);
                dibujar_linea_aditiva(fb, px, py, xx, yy, rr, gg, b, alpha * 0.38 * peso);
            }
            px = xx; py = yy;
        }
    }
}

static void cap_malla(unsigned char *fb, double cx, double cy, double tam, const Estado *s,
                      double r, double g, double b, double alpha, int seed, double t, double peso) {
    int anillos = 2 + (seed % 3);
    int lados = 6 + (seed % 7);
    double vx[5][16], vy[5][16];
    if (anillos > 4) anillos = 4;
    if (lados > 15) lados = 15;
    for (int a = 0; a < anillos; a++) {
        double radio = tam * (0.28 + a * 0.27) * (0.82 + 0.22 * sin(t * 0.65 * s->vel + a + s->fase));
        for (int i = 0; i < lados; i++) {
            double ang = (double)i / lados * PI * 2.0 + t * (0.18 + 0.04 * a) * s->vel + s->fase + a * 0.35;
            double rr = radio * (0.78 + 0.28 * sin(ang * 3.0 + t * 0.6 + seed * 0.01));
            vx[a][i] = cx + cos(ang) * rr * (1.0 + 0.2 * sin(t * 0.24 + s->fase));
            vy[a][i] = cy + sin(ang) * rr * (0.85 + 0.18 * cos(t * 0.3 + s->fase));
        }
    }
    for (int a = 0; a < anillos; a++) {
        for (int i = 0; i < lados; i++) {
            int j = (i + 1) % lados;
            double k = 0.5 + 0.5 * sin((double)i / lados * PI * 6.0 + t * 1.3 * s->vel + a);
            dibujar_linea_aditiva(fb, vx[a][i], vy[a][i], vx[a][j], vy[a][j],
                                  limitar(r + 45 * k, 0, 255), limitar(g + 35 * (1 - k), 0, 255), b,
                                  alpha * 0.22 * peso);
            if (a + 1 < anillos) {
                dibujar_linea_aditiva(fb, vx[a][i], vy[a][i], vx[a + 1][i], vy[a + 1][i], r, g, b, alpha * 0.13 * peso);
            }
            if ((i + a) % 3 == 0) dibujar_punto(fb, vx[a][i], vy[a][i], 1.0 + k, r, g, b, alpha * 0.55 * peso);
        }
    }
}

static void cap_plasma(unsigned char *fb, double cx, double cy, double tam, const Estado *s,
                       double r, double g, double b, double alpha, int seed, double t, double peso) {
    (void)seed;
    double radio = tam * (0.45 + 0.22 * sin(t * 0.45 * s->vel + s->fase));
    double r2, g2, b2;
    hsv_local(0.08 + fraccion(s->fase / (2.0 * PI)), 0.85, 0.9, &r2, &g2, &b2);
    for (int k = 0; k < 3; k++) {
        double ang = t * (0.3 + k * 0.12) * s->vel + s->fase + k * 2.094;
        double ox = cx + cos(ang) * radio * 0.55;
        double oy = cy + sin(ang * 1.3) * radio * 0.45;
        double rr = radio * (0.65 + 0.25 * sin(t * 0.8 + k));
        dibujar_brillo(fb, ox, oy, rr, limitar(r * 0.75 + r2 * 0.25, 0, 255),
                       limitar(g * 0.75 + g2 * 0.25, 0, 255), limitar(b * 0.75 + b2 * 0.25, 0, 255),
                       alpha * 0.36 * peso);
    }
    dibujar_punto(fb, cx, cy, 1.5 + 1.5 * s->caos, r * 1.1, g * 1.1, b * 1.1, alpha * 0.6 * peso);
}

static void cap_estela(unsigned char *fb, double cx, double cy, double tam, const Estado *s,
                       double r, double g, double b, double alpha, int seed, double t, double peso) {
    int brazos = 2 + (seed % 3);
    double px = 0, py = 0;
    for (int brazo = 0; brazo < brazos; brazo++) {
        for (int i = 0; i <= 34; i++) {
            double u = (double)i / 34.0;
            double ang = u * 5.5 * PI + s->fase + brazo * (2.0 * PI / brazos) + t * 0.55 * s->vel;
            double rr = u * tam * (1.35 + 0.25 * sin(t * 0.4 + brazo));
            double xx = cx + cos(ang) * rr * (0.7 + 0.35 * u);
            double yy = cy + sin(ang) * rr * (0.62 + 0.25 * u);
            double k = (1.0 - u) * alpha * 0.55 * peso;
            if (i) dibujar_linea_aditiva(fb, px, py, xx, yy, r, g, b, k);
            if (i % 3 == 0) dibujar_punto(fb, xx, yy, 0.8 + 1.4 * u, r, g, b, k);
            px = xx; py = yy;
        }
    }
}

static void cap_red(unsigned char *fb, double cx, double cy, double tam, const Estado *s,
                    double r, double g, double b, double alpha, int seed, double t, double peso) {
    int n = 9 + (seed % 10);
    if (n > 18) n = 18;
    double px[18], py[18];
    for (int i = 0; i < n; i++) {
        double ang = (double)i / n * PI * 2.0 + s->fase + t * 0.17 * s->vel;
        double rr = tam * (0.4 + 0.45 * fraccion(sin(i * 9.73 + seed * 0.011) * 43758.5453)) *
                    (0.8 + 0.25 * sin(t * 0.5 + i + s->fase));
        px[i] = cx + cos(ang) * rr * (1.0 + 0.35 * s->caos);
        py[i] = cy + sin(ang) * rr * (0.8 + 0.3 * cos(t * 0.31 + i));
    }
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n;
        int k = (i + 3) % n;
        dibujar_linea_aditiva(fb, px[i], py[i], px[j], py[j], r, g, b, alpha * 0.15 * peso);
        if (i % 2 == 0) dibujar_linea_aditiva(fb, px[i], py[i], px[k], py[k], r, g, b, alpha * 0.09 * peso);
        dibujar_punto(fb, px[i], py[i], 0.8 + 1.1 * s->brillo * 0.5, r, g, b, alpha * 0.5 * peso);
    }
}

static void preparar_estado(const Mundo *m, const ReglaE *regs, int nregs, double t, Estado *est) {
    for (int i = 0; i < m->cantidad_entidades; i++) {
        const EntidadMundo *e = &m->entidades[i];
        Estado *s = &est[i];
        s->x = e->x; s->y = e->y; s->z = e->z;
        s->tam = e->tam;
        s->vida = 1.0;
        s->luz = 0.5 + e->carga * 0.15;
        s->extension = 1.0;
        s->erosion = 0;
        s->lobs = 0;
        s->fase = e->fase;
        s->vel = e->velocidad;
        s->progreso = 0;
        s->caos = e->caos;
        s->armonia = e->armonia;
        s->brillo = e->brillo;
        s->movimiento = e->movimiento;
        s->color[0] = e->color[0];
        s->color[1] = e->color[1];
        s->color[2] = e->color[2];
        s->accion = ACC_NINGUNA;
    }
    for (int k = 0; k < nregs; k++) {
        const ReglaE *r = &regs[k];
        if (r->entidad < 0 || r->entidad >= m->cantidad_entidades) continue;
        Estado *s = &est[r->entidad];
        const EntidadMundo *e = &m->entidades[r->entidad];
        double fuerza = r->fuerza;
        double fase = s->fase + r->frecuencia * 0.0013;
        double vel = s->vel > 0.05 ? s->vel : 0.05;
        for (int c = 0; c < nregs; c++) {
            if (regs[c].accion == ACC_CAUSAR && regs[c].causa_de == k) {
                fuerza *= 1.0 + 0.65 * regs[c].fuerza;
                if (regs[c].entidad >= 0 && regs[c].entidad < m->cantidad_entidades) {
                    const EntidadMundo *ce = &m->entidades[regs[c].entidad];
                    s->color[0] = s->color[0] * 0.78 + ce->color[0] * 0.22;
                    s->color[1] = s->color[1] * 0.78 + ce->color[1] * 0.22;
                    s->color[2] = s->color[2] * 0.78 + ce->color[2] * 0.22;
                    s->caos += ce->caos * 0.08;
                    s->brillo += ce->brillo * 0.08;
                }
            }
        }
        if (r->extension > s->extension) s->extension = r->extension;
        switch (r->accion) {
            case ACC_DESVANECER: {
                double ola = 0.5 + 0.5 * sin(t * 0.8 * vel + fase);
                s->vida *= 0.5 + 0.38 * ola;
                s->erosion += 0.4 + fuerza * 0.45;
                s->lobs += 1.0;
                s->accion = ACC_DESVANECER;
                break;
            }
            case ACC_NACER: {
                double ola = 0.5 + 0.5 * sin(t * 0.72 * vel + fase);
                s->tam *= 0.82 + 0.36 * ola * limitar(fuerza, 0.4, 2.0);
                s->luz += 0.25 * (1.0 - ola);
                s->accion = ACC_NACER;
                break;
            }
            case ACC_MOVER: {
                double m = s->movimiento * (0.55 + 0.35 * fuerza);
                s->x += sin(t * 0.29 * vel + fase) * 0.16 * m + sin(t * 0.53 * vel + fase * 2.1) * 0.05 * m;
                s->y += cos(t * 0.25 * vel + fase * 1.3) * 0.13 * m + sin(t * 0.47 * vel + fase * 0.7) * 0.04 * m;
                s->lobs += 0.25;
                s->accion = ACC_MOVER;
                break;
            }
            case ACC_ONDULAR:
                s->lobs += 0.55 + fuerza * 0.3;
                s->x += sin(t * 1.35 * vel + fase) * 0.035 * fuerza * s->movimiento;
                s->y += cos(t * 1.07 * vel + fase) * 0.025 * fuerza * s->movimiento;
                s->luz += 0.12 + 0.08 * sin(t * 0.9 + fase);
                s->accion = ACC_ONDULAR;
                break;
            case ACC_BRILLAR:
                s->luz += 0.5 * (0.5 + 0.5 * sin(t * (0.9 + 0.35 * fuerza) * vel + fase));
                s->brillo *= 1.0 + 0.12 * fuerza;
                s->accion = ACC_BRILLAR;
                break;
            case ACC_SONAR:
                s->lobs += 0.6 + 0.35 * fabs(sin(t * 2.1 * vel + fase));
                s->luz += 0.2 * (0.5 + 0.5 * sin(t * 3.1 * vel + fase));
                s->accion = ACC_SONAR;
                break;
            case ACC_UNIR:
                if (r->objetivo >= 0 && r->objetivo < m->cantidad_entidades) {
                    const EntidadMundo *o = &m->entidades[r->objetivo];
                    double f = 0.22 + 0.2 * sin(t * 0.35 * vel + fase) + 0.12 * limitar(fuerza, 0, 2);
                    f = limitar(f, 0, 0.6);
                    s->x += (o->x - s->x) * f;
                    s->y += (o->y - s->y) * f;
                    s->color[0] = s->color[0] * 0.88 + o->color[0] * 0.12;
                    s->color[1] = s->color[1] * 0.88 + o->color[1] * 0.12;
                    s->color[2] = s->color[2] * 0.88 + o->color[2] * 0.12;
                } else {
                    s->x += (0.5 - s->x) * limitar(0.15 + 0.1 * sin(t * 0.3 + fase), 0, 0.35);
                    s->y += (0.52 - s->y) * limitar(0.15 + 0.1 * sin(t * 0.3 + fase), 0, 0.35);
                }
                s->luz += 0.15;
                s->accion = ACC_UNIR;
                break;
            case ACC_SEPARAR:
                if (r->objetivo >= 0 && r->objetivo < m->cantidad_entidades) {
                    const EntidadMundo *o = &m->entidades[r->objetivo];
                    double dx = s->x - o->x, dy = s->y - o->y;
                    double l = sqrt(dx * dx + dy * dy) + 0.01;
                    double f = 0.18 + 0.16 * sin(t * 0.4 * vel + fase) + 0.1 * limitar(fuerza, 0, 2);
                    s->x += dx / l * f;
                    s->y += dy / l * f;
                } else {
                    double dx = s->x - 0.5, dy = s->y - 0.52;
                    double l = sqrt(dx * dx + dy * dy) + 0.01;
                    s->x += dx / l * 0.12 * (0.5 + 0.5 * sin(t * 0.33 + fase));
                    s->y += dy / l * 0.12 * (0.5 + 0.5 * cos(t * 0.31 + fase));
                }
                s->erosion += 0.14;
                s->accion = ACC_SEPARAR;
                break;
            case ACC_TRANSFORMAR: {
                double giro = t * 0.75 * vel + fase;
                s->color[0] = limitar(s->color[0] + sin(giro) * 55 * fuerza, 0, 255);
                s->color[1] = limitar(s->color[1] + sin(giro + 2.094) * 50 * fuerza, 0, 255);
                s->color[2] = limitar(s->color[2] + sin(giro + 4.188) * 60 * fuerza, 0, 255);
                s->fase += sin(t * 0.21 * vel) * 0.5;
                s->caos += 0.15 * fuerza;
                s->accion = ACC_TRANSFORMAR;
                break;
            }
            case ACC_PENSAR:
                s->lobs += 0.4;
                s->luz += 0.18;
                s->accion = ACC_PENSAR;
                break;
            case ACC_CAUSAR:
                s->luz += 0.3 + 0.16 * sin(t * 1.1 * vel + fase);
                s->lobs += 0.35;
                s->accion = ACC_CAUSAR;
                break;
            case ACC_SER:
                s->luz += 0.12 * (0.5 + 0.5 * sin(t * 0.4 + fase));
                s->accion = ACC_SER;
                break;
            default:
                break;
        }
        s->x = limitar(s->x, 0.03, 0.97);
        s->y = limitar(s->y, 0.05, 0.95);
        s->tam = limitar(s->tam, 0.05, 3.0);
        s->vida = limitar(s->vida, 0.05, 1.6);
        s->luz = limitar(s->luz, 0.1, 4.0);
        s->caos = limitar(s->caos, 0.0, 4.0);
        s->armonia = limitar(s->armonia, 0.0, 1.0);
        s->brillo = limitar(s->brillo, 0.1, 4.0);
        s->movimiento = limitar(s->movimiento, 0.05, 4.0);
        s->progreso = limitar(t * 0.5, 0.0, 1.0);
        (void)e;
    }
}

static void dibujar_entidad(unsigned char *fb, const EntidadMundo *e, const Estado *s,
                            const Mundo *m, double t, int indice) {
    if (!isfinite(s->x) || !isfinite(s->y) || !isfinite(s->tam) || !isfinite(s->luz) ||
        !isfinite(s->vida) || !isfinite(s->fase) || s->tam <= 0) return;
    double cx = limitar(s->x * ANCHO, -ANCHO, ANCHO * 2.0);
    double cy = limitar(s->y * ALTO, -ALTO, ALTO * 2.0);
    double tam = limitar(s->tam * ALTO, 1.5, (double)ALTO * 1.45);
    double alpha = limitar(s->vida * (0.42 + 0.42 * s->brillo) * (0.7 + 0.2 * s->luz), 0, 1.0);
    if (alpha <= 0.01) return;
    double r, g, b;
    paleta_entidad(s, t, 0.0, &r, &g, &b);
    int seed = e->semilla;
    int total = m->cantidad_entidades;
    double peso = total > 28 ? 0.62 : 1.0;
    if (total > 48) peso *= 0.7;
    double radio_brillo = limitar(tam * (0.55 + 0.25 * s->brillo), 4.0, total > 30 ? 22.0 : 38.0);
    dibujar_brillo(fb, cx, cy, radio_brillo, r, g, b, alpha * 0.42 * (0.6 + 0.25 * s->luz));
    int prim = (int)(((unsigned)seed / 7u + (unsigned)e->forma * 3u) % 7u);
    int prim2 = (int)(((unsigned)seed / 13u + (unsigned)e->dominio) % 7u);
    for (int capa = 0; capa < 2; capa++) {
        int p = capa == 0 ? prim : prim2;
        if (capa == 1 && prim2 == prim) continue;
        double w = capa == 0 ? 1.0 : 0.48;
        double r2 = r, g2 = g, b2 = b;
        if (capa == 1) paleta_entidad(s, t, 0.14 + 0.03 * e->dominio, &r2, &g2, &b2);
        switch (p) {
            case 0: cap_campo(fb, cx, cy, tam, s, r2, g2, b2, alpha, seed + capa * 17, t, w * peso); break;
            case 1: cap_enjambre(fb, cx, cy, tam, s, r2, g2, b2, alpha, seed + capa * 19, t, w * peso); break;
            case 2: cap_filamentos(fb, cx, cy, tam, s, r2, g2, b2, alpha, seed + capa * 23, t, w * peso); break;
            case 3: cap_malla(fb, cx, cy, tam, s, r2, g2, b2, alpha, seed + capa * 29, t, w * peso); break;
            case 4: cap_plasma(fb, cx, cy, tam, s, r2, g2, b2, alpha, seed + capa * 31, t, w * peso); break;
            case 5: cap_estela(fb, cx, cy, tam, s, r2, g2, b2, alpha, seed + capa * 37, t, w * peso); break;
            default: cap_red(fb, cx, cy, tam, s, r2, g2, b2, alpha, seed + capa * 41, t, w * peso); break;
        }
    }
    (void)indice;
}

static void dibujar_sinergias(unsigned char *fb, const Mundo *m, const Estado *est,
                              const ReglaE *regs, int nregs, double t) {
    for (int k = 0; k < nregs; k++) {
        const ReglaE *r = &regs[k];
        if (r->entidad < 0 || r->entidad >= m->cantidad_entidades) continue;
        const Estado *s = &est[r->entidad];
        double cx = s->x * ANCHO, cy = s->y * ALTO;
        double r1, g1, b1, r2, g2, b2;
        paleta_entidad(s, t, 0.0, &r1, &g1, &b1);
        if (r->objetivo >= 0 && r->objetivo < m->cantidad_entidades) {
            const Estado *o = &est[r->objetivo];
            double ox = o->x * ANCHO, oy = o->y * ALTO;
            paleta_entidad(o, t, 0.0, &r2, &g2, &b2);
            double dx = ox - cx, dy = oy - cy;
            double len = sqrt(dx * dx + dy * dy);
            if (len > 1.0) {
                double nx = -dy / len, ny = dx / len;
                int lineas = 2 + (k % 3);
                for (int l = 0; l < lineas; l++) {
                    double px = 0, py = 0;
                    double amp = (6.0 + 8.0 * sin(t * 0.5 + k + l)) * limitar(r->fuerza, 0.4, 2.2);
                    for (int i = 0; i <= 26; i++) {
                        double u = (double)i / 26.0;
                        double w = sin(u * PI) * sin(u * PI * (2.0 + l) + t * (0.7 + 0.2 * l) + s->fase);
                        double xx = cx + dx * u + nx * amp * w;
                        double yy = cy + dy * u + ny * amp * w;
                        if (i) {
                            double cr = limitar(r1 * (1 - u) + r2 * u, 0, 255);
                            double cg = limitar(g1 * (1 - u) + g2 * u, 0, 255);
                            double cb = limitar(b1 * (1 - u) + b2 * u, 0, 255);
                            dibujar_linea_aditiva(fb, px, py, xx, yy, cr, cg, cb,
                                                  limitar(s->vida * o->vida * 0.32 * r->fuerza * 0.6, 0, 0.6));
                        }
                        px = xx; py = yy;
                    }
                }
                double chispa = fraccion(t * (0.12 + 0.07 * r->fuerza) + k * 0.17);
                double xx = cx + dx * chispa + nx * sin(chispa * PI) * 6.0;
                double yy = cy + dy * chispa + ny * sin(chispa * PI) * 6.0;
                dibujar_punto(fb, xx, yy, 1.8 + 1.2 * sin(t * 2.0 + k), r2, g2, b2, 0.55);
            }
        }
        if (r->accion == ACC_SONAR) {
            for (int onda = 0; onda < 3; onda++) {
                double fase = fraccion(t * (0.22 + 0.08 * r->fuerza) + onda * 0.33 + k * 0.11);
                double radio = fase * (42.0 + 16.0 * s->extension);
                int pasos = 44;
                double px = 0, py = 0;
                for (int i = 0; i <= pasos; i++) {
                    double ang = (double)i / pasos * PI * 2.0;
                    double xx = cx + cos(ang) * radio * (0.85 + 0.2 * sin(t + k));
                    double yy = cy + sin(ang) * radio * 0.78;
                    if (i) dibujar_linea_aditiva(fb, px, py, xx, yy, r1, g1, b1, (1.0 - fase) * 0.16 * s->vida);
                    px = xx; py = yy;
                }
            }
        } else if (r->accion == ACC_PENSAR) {
            for (int eco = 1; eco <= 3; eco++) {
                double radio = limitar(s->tam * ALTO * (0.35 + eco * 0.22), 4, 34);
                int pasos = 28;
                double px = 0, py = 0;
                double ox = cx + sin(t * 0.6 + eco * 1.9) * 7.0 * eco;
                double oy = cy + cos(t * 0.5 + eco * 1.3) * 5.0 * eco;
                for (int i = 0; i <= pasos; i++) {
                    double ang = (double)i / pasos * PI * 2.0 + t * 0.1 * eco;
                    double xx = ox + cos(ang) * radio;
                    double yy = oy + sin(ang) * radio * 0.8;
                    if (i) dibujar_linea_aditiva(fb, px, py, xx, yy, r1, g1, b1, 0.15 / eco * s->vida);
                    px = xx; py = yy;
                }
            }
        } else if (r->accion == ACC_DESVANECER) {
            int n = 42;
            for (int i = 0; i < n; i++) {
                double u = azar_particula(m->entidades[r->entidad].semilla, i, 31);
                double v = azar_particula(m->entidades[r->entidad].semilla, i, 37);
                double fase = fraccion(t * 0.35 + (double)i / n + (u + 1.0) * 0.25);
                double dist = fase * (16.0 + 24.0 * s->extension);
                double xx = cx + v * s->tam * 18.0 + u * dist;
                double yy = cy + u * s->tam * 12.0 - fabs(v) * dist * 0.8;
                dibujar_punto(fb, xx, yy, 0.8 + 1.3 * (1.0 - fase), r1, g1, b1,
                              (1.0 - fase) * 0.38 * s->vida);
            }
        } else if (r->accion == ACC_CAUSAR && r->causa_de >= 0 && r->causa_de < nregs) {
            const ReglaE *rc = &regs[r->causa_de];
            if (rc->entidad >= 0 && rc->entidad < m->cantidad_entidades && rc->entidad != r->entidad) {
                const Estado *sc = &est[rc->entidad];
                double px = sc->x * ANCHO, py = sc->y * ALTO;
                double dx = cx - px, dy = cy - py;
                double nx = -dy, ny = dx;
                double l = sqrt(nx * nx + ny * ny) + 0.01;
                nx /= l; ny /= l;
                double prevx = 0, prevy = 0;
                for (int i = 0; i <= 20; i++) {
                    double u = (double)i / 20.0;
                    double w = sin(u * PI) * sin(t * 0.7 + k + u * 4.0) * 11.0;
                    double xx = px + dx * u + nx * w;
                    double yy = py + dy * u + ny * w;
                    if (i) dibujar_linea_aditiva(fb, prevx, prevy, xx, yy, r1, g1, b1, 0.18 * s->vida);
                    prevx = xx; prevy = yy;
                }
            }
        }
    }
}

static void fondo(unsigned char *fb, const Mundo *m, double t) {
    if (!m || m->cantidad_entidades <= 0) {
        memset(fb, 0, (size_t)ANCHO * ALTO * 3);
        return;
    }
    double base[3] = { 6, 8, 15 };
    double acento[3] = { 0, 0, 0 };
    int n = m->cantidad_entidades;
    if (n > 8) n = 8;
    for (int i = 0; i < n; i++) {
        const EntidadMundo *e = &m->entidades[i];
        base[0] += e->color[0] * 0.025;
        base[1] += e->color[1] * 0.025;
        base[2] += e->color[2] * 0.025;
        acento[0] += e->color[0] * (i % 2 ? 0.01 : -0.008);
        acento[1] += e->color[1] * (i % 3 ? 0.01 : -0.008);
        acento[2] += e->color[2] * (i % 2 ? -0.008 : 0.01);
    }
    double f1 = 2.0 + (m->entidades[0].semilla % 5) * 0.37;
    double f2 = 1.4 + (m->entidades[0].semilla % 7) * 0.23;
    double ph = m->entidades[0].fase;
    for (int y = 0; y < ALTO; y++) {
        double v = (double)y / ALTO;
        for (int x = 0; x < ANCHO; x++) {
            double u = (double)x / ANCHO;
            double onda = sin(u * 4.5 * f1 + t * 0.22 + ph) * cos(v * 3.8 * f2 - t * 0.17 + ph * 0.7);
            double onda2 = sin((u + v) * 7.0 * f1 - t * 0.11) * 0.5;
            double dx = u - 0.5, dy = v - 0.5;
            double vig = 1.0 - limitar(sqrt(dx * dx + dy * dy) * 0.82, 0, 0.72);
            unsigned char *p = fb + ((size_t)y * ANCHO + (size_t)x) * 3;
            p[0] = (unsigned char)limitar((base[0] + acento[0] * onda * 4.0 + onda2 * 4.0) * vig, 0, 255);
            p[1] = (unsigned char)limitar((base[1] + acento[1] * onda * 4.0 + onda2 * 4.0) * vig, 0, 255);
            p[2] = (unsigned char)limitar((base[2] + acento[2] * onda * 4.0 + onda2 * 5.0) * vig, 0, 255);
        }
    }
}

static int crear_directorios(const char *ruta) {
    char tmp[1024];
    if (!ruta || !ruta[0] || strlen(ruta) >= sizeof tmp) return -1;
    snprintf(tmp, sizeof tmp, "%s", ruta);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = 0;
            if (mkdir(tmp, 0755) != 0 && errno != EEXIST) return -1;
            *p = '/';
        }
    }
    if (mkdir(tmp, 0755) != 0 && errno != EEXIST) return -1;
    struct stat st;
    if (stat(tmp, &st) != 0 || !S_ISDIR(st.st_mode)) return -1;
    return 0;
}

static int escribir_ppm(const char *ruta, const unsigned char *fb) {
    FILE *f = fopen(ruta, "wb");
    if (!f) return -1;
    int ok = fprintf(f, "P6\n%d %d\n255\n", ANCHO, ALTO) > 0 &&
             fwrite(fb, 1, (size_t)ANCHO * ALTO * 3, f) == (size_t)ANCHO * ALTO * 3;
    if (fclose(f) != 0) ok = 0;
    return ok ? 0 : -1;
}

static void poner_u16(unsigned char *p, uint16_t v) { p[0] = (unsigned char)(v & 255); p[1] = (unsigned char)(v >> 8); }
static void poner_u32(unsigned char *p, uint32_t v) {
    p[0] = (unsigned char)(v & 255); p[1] = (unsigned char)((v >> 8) & 255);
    p[2] = (unsigned char)((v >> 16) & 255); p[3] = (unsigned char)((v >> 24) & 255);
}

static int escribir_wav(const char *ruta, const unsigned char *pcm, size_t muestras) {
    FILE *f = fopen(ruta, "wb");
    if (!f) return -1;
    unsigned char cab[44];
    uint32_t datos = (uint32_t)(muestras * 2);
    memcpy(cab, "RIFF", 4);
    poner_u32(cab + 4, datos + 36);
    memcpy(cab + 8, "WAVEfmt ", 8);
    poner_u32(cab + 16, 16);
    poner_u16(cab + 20, 1);
    poner_u16(cab + 22, 1);
    poner_u32(cab + 24, 44100);
    poner_u32(cab + 28, 88200);
    poner_u16(cab + 32, 2);
    poner_u16(cab + 34, 16);
    memcpy(cab + 36, "data", 4);
    poner_u32(cab + 40, datos);
    int ok = fwrite(cab, 1, 44, f) == 44 && fwrite(pcm, 1, muestras * 2, f) == muestras * 2;
    if (fclose(f) != 0) ok = 0;
    return ok ? 0 : -1;
}

static double voz_regla(const Mundo *m, const ReglaE *r, const EntidadMundo *e, double t, double amp_sin, double freq_sin, int k) {
    (void)m;
    double vel = e->velocidad > 0.05 ? e->velocidad : 0.05;
    double fase = e->fase + k * 0.37;
    double f = ((double)r->frecuencia * (0.55 + e->armonia * 0.6 + e->tam * 0.55)) * freq_sin;
    f = limitar(f, 28.0, 5200.0);
    double swing = 1.0 + 0.035 * sin(t * (0.13 + 0.02 * e->caos) * vel + fase);
    double p = 2.0 * PI * f * t * swing;
    double lfo = 0.6 + 0.4 * sin(t * (0.43 + 0.07 * vel) + fase);
    double caos = 0.25 + 0.45 * e->caos;
    double x = 0;
    switch (r->accion) {
        case ACC_DESVANECER: {
            double n = ruido((uint64_t)(int64_t)(t * 44100.0) + (uint64_t)(uint32_t)e->semilla * 977ULL + (uint64_t)k * 131ULL);
            double env = 0.55 + 0.35 * sin(t * 0.31 * vel + fase);
            x = (sin(p) * 0.35 + sin(p * 2.71 + 0.5 * sin(t * 0.21 + fase)) * 0.25 + n * caos * 0.35) * env;
            break;
        }
        case ACC_NACER: {
            double env = 0.35 + 0.65 * (0.5 + 0.5 * sin(t * 0.27 * vel + fase));
            x = (sin(p) * 0.55 + sin(p * 2.0 + sin(t * 0.4) * 0.8) * 0.25) * env;
            break;
        }
        case ACC_MOVER: {
            double doppler = 1.0 + 0.08 * sin(t * 0.55 * vel + fase);
            x = sin(p * doppler + sin(t * 0.33 * vel) * 1.2) * lfo * 0.7;
            break;
        }
        case ACC_ONDULAR: {
            double vib = sin(p + sin(t * 1.1 * vel + fase) * 1.6);
            double n = ruido((uint64_t)(int64_t)(t * 44100.0) + (uint64_t)(uint32_t)e->semilla * 71ULL);
            x = (vib * 0.6 + sin(p * 0.5 + t * 0.9) * 0.25 + n * caos * 0.12) * lfo;
            break;
        }
        case ACC_BRILLAR: {
            double spark = 0.55 + 0.45 * sin(t * 3.4 * vel + fase);
            x = (sin(p) * 0.42 + sin(p * 2.76 + 0.4) * 0.28 + sin(p * 5.4 + 1.2) * 0.16 + sin(p * 0.5) * 0.14) * spark;
            break;
        }
        case ACC_SONAR: {
            double pulso = 0.4 + 0.6 * fabs(sin(t * (0.8 + 0.3 * vel) + fase));
            x = (sin(p) * 0.5 + sin(p * 1.5 + 0.7) * 0.27 + sin(p * 2.0 + 1.3) * 0.18 + sin(p * 3.0) * 0.1) * pulso;
            break;
        }
        case ACC_UNIR: {
            double desfase = 0.15 * sin(t * 0.18 * vel + fase);
            x = (sin(p * (1.0 - desfase)) + sin(p * (1.5 + desfase)) * 0.55 + sin(p * 0.5) * 0.2) * 0.38;
            break;
        }
        case ACC_SEPARAR: {
            double desfase = 0.25 * sin(t * 0.21 * vel + fase);
            double n = ruido((uint64_t)(int64_t)(t * 44100.0) + (uint64_t)(uint32_t)e->semilla * 53ULL);
            x = (sin(p * (1.0 + desfase)) + sin(p * (1.5 - desfase)) * 0.5 + n * caos * 0.2) * 0.37;
            break;
        }
        case ACC_TRANSFORMAR: {
            double fm = sin(p * 0.5 + sin(t * 0.33 * vel + fase) * 2.2);
            x = (sin(p + fm * 0.8) * 0.5 + sin(p * 2.02 + fm) * 0.25) * 0.7;
            break;
        }
        case ACC_PENSAR: {
            double eco = t > 0.31 ? sin(p * 0.999 * (t - 0.31) / (t + 0.001)) * 0.28 : 0.0;
            x = (sin(p) * 0.42 + eco + sin(p * 1.5 + 0.5) * 0.12) * 0.8;
            break;
        }
        case ACC_CAUSAR: {
            double pulso = 0.5 + 0.5 * sin(t * 0.47 * vel + fase);
            x = (sin(p * 0.5) * 0.55 + sin(p * 0.25) * 0.3 + sin(p) * 0.15) * pulso * 0.8;
            break;
        }
        case ACC_SER:
            x = (sin(p * 0.75) * 0.42 + sin(p * 1.5 + 0.4) * 0.18) * 0.75;
            break;
        default:
            x = 0;
            break;
    }
    double amp = r->fuerza * (0.22 + 0.2 * e->brillo) * amp_sin;
    if (amp > 1.2) amp = 1.2;
    return x * amp;
}

static int cargar_reglas(const Mundo *m, ReglaE *regs) {
    int n = m->cantidad_reglas;
    if (n > MUNDO_MAX_REGLAS) n = MUNDO_MAX_REGLAS;
    for (int i = 0; i < n; i++) {
        regs[i].accion = m->reglas[i].accion;
        regs[i].entidad = m->reglas[i].entidad;
        regs[i].objetivo = m->reglas[i].objetivo;
        regs[i].causa_de = m->reglas[i].causa_de;
        regs[i].fuerza = m->reglas[i].fuerza;
        regs[i].extension = m->reglas[i].extension;
        regs[i].frecuencia = m->reglas[i].frecuencia;
        regs[i].vel = 1.0;
    }
    return n;
}

static void renderizar_t(const Mundo *m, const ReglaE *regs, int nregs, double t, unsigned char *fb) {
    if (m->cantidad_entidades <= 0) {
        memset(fb, 0, (size_t)ANCHO * ALTO * 3);
        return;
    }
    Estado est[MUNDO_MAX_ENTIDADES];
    preparar_estado(m, regs, nregs, t, est);
    fondo(fb, m, t);
    for (int i = 0; i < m->cantidad_entidades; i++) {
        dibujar_entidad(fb, &m->entidades[i], &est[i], m, t, i);
    }
    dibujar_sinergias(fb, m, est, regs, nregs, t);
}

int escena_cuadro(const Mundo *m, int cuadro, unsigned char *fb) {
    if (!m || !fb || cuadro < 0 || m->cuadros <= 0) return -1;
    if (m->cantidad_entidades < 0 || m->cantidad_entidades > MUNDO_MAX_ENTIDADES) return -1;
    if (m->cantidad_reglas < 0 || m->cantidad_reglas > MUNDO_MAX_REGLAS) return -1;
    ReglaE regs[MUNDO_MAX_REGLAS];
    int nregs = cargar_reglas(m, regs);
    double duracion = (double)m->muestras / 44100.0;
    if (duracion <= 0) duracion = 1;
    double t = (double)(cuadro % m->cuadros) / (double)m->cuadros * duracion;
    renderizar_t(m, regs, nregs, t, fb);
    return 0;
}

int escena_cuadro_tiempo(const Mundo *m, double t, unsigned char *fb) {
    if (!m || !fb || !isfinite(t)) return -1;
    if (m->cantidad_entidades < 0 || m->cantidad_entidades > MUNDO_MAX_ENTIDADES) return -1;
    if (m->cantidad_reglas < 0 || m->cantidad_reglas > MUNDO_MAX_REGLAS) return -1;
    ReglaE regs[MUNDO_MAX_REGLAS];
    int nregs = cargar_reglas(m, regs);
    renderizar_t(m, regs, nregs, t, fb);
    return 0;
}

int escena_audio_tramo(const Mundo *m, unsigned char *pcm, int muestras, double inicio) {
    if (!m || !pcm || muestras < 0 || muestras > 44100 * 10 || !isfinite(inicio)) return -1;
    if (m->cantidad_entidades < 0 || m->cantidad_entidades > MUNDO_MAX_ENTIDADES) return -1;
    if (m->cantidad_reglas < 0 || m->cantidad_reglas > MUNDO_MAX_REGLAS) return -1;
    if (m->cantidad_entidades <= 0) {
        memset(pcm, 0, (size_t)muestras * 2);
        return 0;
    }
    ReglaE regs[MUNDO_MAX_REGLAS];
    int nregs = cargar_reglas(m, regs);
    double amp_sin[MUNDO_MAX_REGLAS], freq_sin[MUNDO_MAX_REGLAS];
    for (int i = 0; i < nregs; i++) { amp_sin[i] = 1.0; freq_sin[i] = 1.0; }
    for (int k = 0; k < nregs; k++) {
        if (regs[k].accion == ACC_CAUSAR && regs[k].causa_de >= 0 && regs[k].causa_de < nregs) {
            int obj = regs[k].causa_de;
            amp_sin[obj] *= 1.0 + 0.3 * limitar(regs[k].fuerza, 0, 2);
            freq_sin[obj] *= 1.0 + 0.04 * sin(regs[k].entidad * 1.7);
        }
        if (regs[k].objetivo >= 0 && regs[k].objetivo < m->cantidad_entidades &&
            regs[k].entidad >= 0 && regs[k].entidad < m->cantidad_entidades) {
            const EntidadMundo *eo = &m->entidades[regs[k].objetivo];
            freq_sin[k] *= 0.9 + 0.25 * eo->armonia;
        }
    }
    int nact = 0;
    int activos[32];
    for (int k = 0; k < nregs; k++) {
        if (regs[k].entidad < 0 || regs[k].entidad >= m->cantidad_entidades) continue;
        if (nact < 32) {
            int pos = nact++;
            while (pos > 0 && regs[activos[pos - 1]].fuerza < regs[k].fuerza) {
                activos[pos] = activos[pos - 1];
                pos--;
            }
            activos[pos] = k;
        } else if (regs[k].fuerza > regs[activos[31]].fuerza) {
            int pos = 31;
            while (pos > 0 && regs[activos[pos - 1]].fuerza < regs[k].fuerza) {
                activos[pos] = activos[pos - 1];
                pos--;
            }
            activos[pos] = k;
        }
    }
    for (int i = 0; i < muestras; i++) {
        double t = inicio + (double)i / 44100.0;
        double suma = 0;
        for (int a = 0; a < nact; a++) {
            int k = activos[a];
            const ReglaE *r = &regs[k];
            suma += voz_regla(m, r, &m->entidades[r->entidad], t, amp_sin[k], freq_sin[k], k);
        }
        int nbed = m->cantidad_entidades > 6 ? 6 : m->cantidad_entidades;
        for (int j = 0; j < nbed; j++) {
            const EntidadMundo *e = &m->entidades[j];
            double fbed = 46.0 + (double)(e->semilla % 190) + e->tam * 80.0;
            double fase = e->fase + t * (0.07 + 0.03 * e->velocidad);
            suma += sin(2.0 * PI * fbed * t + fase) * 0.03 * (0.5 + 0.5 * e->armonia);
        }
        suma /= (1.0 + nact * 0.4);
        suma = suma / (1.0 + fabs(suma));
        int16_t s = (int16_t)limitar(suma * 26000.0, -32767, 32767);
        poner_u16(pcm + (size_t)i * 2, (uint16_t)s);
    }
    return 0;
}

int escena_audio(const Mundo *m, unsigned char *pcm) {
    if (!m || !pcm || m->muestras < 0 || m->muestras > 44100 * 60) return -1;
    if (escena_audio_tramo(m, pcm, m->muestras, 0.0) != 0) return -1;
    int fade = m->muestras / 40;
    if (fade > 800) fade = 800;
    if (fade < 1) fade = 1;
    for (int i = 0; i < m->muestras; i++) {
        double env = 1.0;
        if (i < fade) env = (double)i / fade;
        else if (i > m->muestras - fade) env = (double)(m->muestras - i) / fade;
        int16_t s;
        memcpy(&s, pcm + (size_t)i * 2, sizeof s);
        s = (int16_t)(s * env);
        poner_u16(pcm + (size_t)i * 2, (uint16_t)s);
    }
    return 0;
}

int ejecutar_mundo(const Mundo *m, const char *carpeta, const char *nombre, int escribir, ResultadoMundo *res) {
    if (!m || !res) return -1;
    memset(res, 0, sizeof *res);
    if (m->cuadros < 1 || m->cuadros > 3600 || m->muestras < 1 || m->muestras > 44100 * 60) return -1;
    if (m->cantidad_entidades < 0 || m->cantidad_entidades > MUNDO_MAX_ENTIDADES) return -1;
    if (m->cantidad_reglas < 0 || m->cantidad_reglas > MUNDO_MAX_REGLAS) return -1;
    res->cuadros = m->cuadros;
    res->muestras = m->muestras;
    res->ancho = ANCHO;
    res->alto = ALTO;
    unsigned char *fb = malloc((size_t)ANCHO * ALTO * 3);
    if (!fb) return -1;
    Buffer todos = {0};
    char dir[1024];
    if (escribir && carpeta) {
        size_t lc = strlen(carpeta), ln = nombre ? strlen(nombre) : 0;
        if (!nombre || !ln || lc + ln + 2 > sizeof dir) {
            free(fb);
            return -1;
        }
        memcpy(dir, carpeta, lc);
        dir[lc] = '/';
        memcpy(dir + lc + 1, nombre, ln);
        dir[lc + ln + 1] = 0;
        if (crear_directorios(dir) != 0) {
            free(fb);
            return -1;
        }
    } else dir[0] = 0;
    ReglaE regs[MUNDO_MAX_REGLAS];
    int nregs = cargar_reglas(m, regs);
    for (int cuadro = 0; cuadro < m->cuadros; cuadro++) {
        renderizar_t(m, regs, nregs,
                     (double)cuadro / (double)m->cuadros * ((double)m->muestras / 44100.0), fb);
        if (escribir && dir[0]) {
            char ruta[1200];
            if (snprintf(ruta, sizeof ruta, "%s/cuadro_%03d.ppm", dir, cuadro) >= (int)sizeof ruta ||
                escribir_ppm(ruta, fb) != 0) {
                buffer_liberar(&todos);
                free(fb);
                return -1;
            }
        }
        if (buffer_agregar(&todos, fb, (size_t)ANCHO * ALTO * 3)) {
            buffer_liberar(&todos);
            free(fb);
            return -1;
        }
    }
    sha256_hex(todos.datos, todos.largo, res->hash_cuadros);
    buffer_liberar(&todos);
    free(fb);
    size_t bytes_pcm = (size_t)m->muestras * 2;
    unsigned char *pcm = malloc(bytes_pcm ? bytes_pcm : 1);
    if (!pcm) return -1;
    if (escena_audio(m, pcm) != 0) {
        free(pcm);
        return -1;
    }
    sha256_hex(pcm, bytes_pcm, res->hash_audio);
    if (escribir && dir[0]) {
        char ruta[1200];
        if (snprintf(ruta, sizeof ruta, "%s/sonido.wav", dir) >= (int)sizeof ruta ||
            escribir_wav(ruta, pcm, (size_t)m->muestras) != 0) {
            free(pcm);
            return -1;
        }
    }
    free(pcm);
    return 0;
}
