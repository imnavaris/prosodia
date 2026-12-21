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
    int accion;
    double progreso;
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

static void color_pixel(unsigned char *fb, int x, int y, double r, double g, double b, double a) {
    if (x < 0 || y < 0 || x >= ANCHO || y >= ALTO || a <= 0) return;
    if (a > 1) a = 1;
    unsigned char *p = fb + ((size_t)y * ANCHO + (size_t)x) * 3;
    double nr = r * a + p[0] * (1 - a);
    double ng = g * a + p[1] * (1 - a);
    double nb = b * a + p[2] * (1 - a);
    p[0] = (unsigned char)limitar(nr, 0, 255);
    p[1] = (unsigned char)limitar(ng, 0, 255);
    p[2] = (unsigned char)limitar(nb, 0, 255);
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
    return ruido((uint64_t)(unsigned)semilla * 0x9e3779b97f4a7c15ULL + (uint64_t)i * 0xbf58476d1ce4e5b9ULL + (uint64_t)sal * 0x94d049bb133111ebULL);
}

static void dibujar_linea(unsigned char *fb, double x0, double y0, double x1, double y1,
                          double r, double g, double b, double a) {
    double dx = x1 - x0, dy = y1 - y0;
    double pasos = fabs(dx) > fabs(dy) ? fabs(dx) : fabs(dy);
    if (pasos < 1) pasos = 1;
    if (pasos > 800) pasos = 800;
    for (int i = 0; i <= (int)pasos; i++) {
        double t = (double)i / pasos;
        color_pixel(fb, (int)(x0 + dx * t), (int)(y0 + dy * t), r, g, b, a);
    }
}

static void dibujar_circulo(unsigned char *fb, double cx, double cy, double radio,
                            double r, double g, double b, double a, int relleno) {
    int rx = (int)radio + 1;
    for (int dy = -rx; dy <= rx; dy++) {
        for (int dx = -rx; dx <= rx; dx++) {
            double d = sqrt(dx * dx + dy * dy);
            if (relleno) {
                if (d <= radio) color_pixel(fb, (int)cx + dx, (int)cy + dy, r, g, b, a * (1 - d / (radio + 1) * 0.35));
            } else if (fabs(d - radio) < 1.1) {
                color_pixel(fb, (int)cx + dx, (int)cy + dy, r, g, b, a);
            }
        }
    }
}

static void dibujar_brillo(unsigned char *fb, double cx, double cy, double radio,
                           double r, double g, double b, double a) {
    int rx = (int)radio + 1;
    for (int dy = -rx; dy <= rx; dy++) {
        for (int dx = -rx; dx <= rx; dx++) {
            double d = sqrt(dx * dx + dy * dy) / (radio + 0.001);
            if (d >= 1) continue;
            double k = (1 - d) * (1 - d) * a;
            sumar_pixel(fb, (int)cx + dx, (int)cy + dy, r, g, b, k);
        }
    }
}

static void dibujar_arco(unsigned char *fb, int semilla, double x0, double y0, double longitud,
                         double angulo, double r, double g, double b, double a, int prof) {
    if (prof <= 0 || longitud < 2) return;
    double x1 = x0 + cos(angulo) * longitud;
    double y1 = y0 + sin(angulo) * longitud;
    dibujar_linea(fb, x0, y0, x1, y1, r, g, b, a);
    double rama = 0.62 + 0.12 * azar_particula(semilla, prof, 1);
    dibujar_arco(fb, semilla, x1, y1, longitud * rama, angulo - 0.42 - 0.15 * azar_particula(semilla, prof, 2),
                 r * 0.9, g * 1.04, b * 0.9, a * 0.86, prof - 1);
    dibujar_arco(fb, semilla, x1, y1, longitud * rama, angulo + 0.42 + 0.15 * azar_particula(semilla, prof, 3),
                 r * 1.05, g * 0.96, b * 0.9, a * 0.86, prof - 1);
    if (prof <= 2 && (semilla & 1)) {
        dibujar_circulo(fb, x1, y1, 1.5 + (semilla % 3), r * 1.3, g * 1.15, b * 0.9, a * 0.8, 1);
    }
}

static void preparar_estado(const Mundo *m, const ReglaE *regs, int nregs, double t, Estado *est) {
    for (int i = 0; i < m->cantidad_entidades; i++) {
        const EntidadMundo *e = &m->entidades[i];
        Estado *s = &est[i];
        s->x = e->x; s->y = e->y; s->z = e->z;
        s->tam = e->tam; s->vida = 1.0; s->luz = 0.55; s->extension = 1.0;
        s->erosion = 0; s->lobs = 0; s->fase = e->fase; s->vel = 1.0;
        s->color[0] = e->color[0]; s->color[1] = e->color[1]; s->color[2] = e->color[2];
        s->accion = ACC_NINGUNA; s->progreso = 0;
    }
    double duracion = (double)m->muestras / 44100.0;
    if (duracion <= 0) duracion = 1;
    for (int k = 0; k < nregs; k++) {
        const ReglaE *r = &regs[k];
        if (r->entidad < 0 || r->entidad >= m->cantidad_entidades) continue;
        Estado *s = &est[r->entidad];
        double prog = limitar(t / duracion, 0, 1);
        double fuerza = r->fuerza;
        for (int c = 0; c < nregs; c++) {
            if (regs[c].accion == ACC_CAUSAR && regs[c].causa_de == k) {
                fuerza *= 1.0 + 0.65 * regs[c].fuerza;
                if (regs[c].entidad >= 0 && regs[c].entidad < m->cantidad_entidades) {
                    s->color[0] = s->color[0] * 0.82 + m->entidades[regs[c].entidad].color[0] * 0.18;
                    s->color[1] = s->color[1] * 0.82 + m->entidades[regs[c].entidad].color[1] * 0.18;
                    s->color[2] = s->color[2] * 0.82 + m->entidades[regs[c].entidad].color[2] * 0.18;
                }
            }
        }
        if (r->extension > s->extension) s->extension = r->extension;
        switch (r->accion) {
            case ACC_DESVANECER:
                s->vida *= exp(-fuerza * prog * 1.55);
                s->erosion += 0.35 + fuerza * 0.5;
                s->lobs += 1;
                s->accion = ACC_DESVANECER;
                break;
            case ACC_NACER: {
                double g = limitar(0.12 + prog * fuerza * 0.95, 0.12, 1.35);
                s->tam *= g;
                s->luz += 0.25 * (1 - prog);
                break;
            }
            case ACC_MOVER: {
                double ang = s->fase;
                double vel = (0.14 + 0.22 * fuerza) * r->extension;
                s->x = s->x + cos(ang) * vel * t * 0.55;
                s->y = s->y + sin(ang * 1.7) * vel * t * 0.32;
                s->x = s->x - floor(s->x);
                s->y = limitar(s->y, 0.12, 0.9);
                s->lobs += 0.2;
                break;
            }
            case ACC_ONDULAR:
                s->lobs += 0.55 + fuerza * 0.25;
                s->x += sin(t * 1.8 + s->fase) * 0.035 * fuerza;
                s->y += cos(t * 1.3 + s->fase) * 0.02 * fuerza;
                s->luz += 0.15;
                break;
            case ACC_BRILLAR:
                s->luz += 0.55 * (0.5 + 0.5 * sin(t * (2.0 + fuerza) * 2.1 + s->fase));
                break;
            case ACC_SONAR:
                s->lobs += 0.8 + 0.4 * fabs(sin(t * 5.0 + s->fase));
                s->luz += 0.25 * (0.5 + 0.5 * sin(t * 6.0 + s->fase));
                break;
            case ACC_UNIR:
                if (r->objetivo >= 0 && r->objetivo < m->cantidad_entidades) {
                    double f = limitar(prog * fuerza * 0.75, 0, 0.85);
                    s->x += (m->entidades[r->objetivo].x - s->x) * f;
                    s->y += (m->entidades[r->objetivo].y - s->y) * f;
                } else {
                    s->x += (0.5 - s->x) * limitar(prog * fuerza * 0.5, 0, 0.7);
                    s->y += (0.55 - s->y) * limitar(prog * fuerza * 0.5, 0, 0.7);
                }
                s->luz += 0.2;
                break;
            case ACC_SEPARAR:
                if (r->objetivo >= 0 && r->objetivo < m->cantidad_entidades) {
                    double dx = s->x - m->entidades[r->objetivo].x;
                    double dy = s->y - m->entidades[r->objetivo].y;
                    double l = sqrt(dx * dx + dy * dy) + 0.01;
                    s->x += dx / l * prog * fuerza * 0.35;
                    s->y += dy / l * prog * fuerza * 0.25;
                } else {
                    double dx = s->x - 0.5, dy = s->y - 0.55;
                    double l = sqrt(dx * dx + dy * dy) + 0.01;
                    s->x += dx / l * prog * fuerza * 0.3;
                    s->y += dy / l * prog * fuerza * 0.25;
                }
                s->erosion += 0.15;
                break;
            case ACC_TRANSFORMAR:
                s->color[0] = limitar(s->color[0] + sin(t * 1.4 + s->fase) * 42 * fuerza, 0, 255);
                s->color[1] = limitar(s->color[1] + sin(t * 1.9 + s->fase + 2.1) * 38 * fuerza, 0, 255);
                s->color[2] = limitar(s->color[2] + sin(t * 2.3 + s->fase + 4.2) * 46 * fuerza, 0, 255);
                s->fase += t * 0.35 * fuerza;
                break;
            case ACC_PENSAR:
                s->lobs += 0.35;
                s->luz += 0.2;
                break;
            case ACC_CAUSAR:
                s->luz += 0.35 + 0.2 * sin(t * 2.0 + s->fase);
                s->lobs += 0.45;
                break;
            case ACC_SER:
                s->luz += 0.1;
                break;
            default:
                break;
        }
        s->x = limitar(s->x, 0.04, 0.96);
        s->y = limitar(s->y, 0.08, 0.94);
        s->tam = limitar(s->tam, 0.05, 3.0);
        s->progreso = prog;
    }
}

static void dibujar_entidad(unsigned char *fb, const EntidadMundo *e, const Estado *s,
                            const ReglaE *regs, int nregs, double t, double alpha) {
    (void)regs;
    (void)nregs;
    if (!isfinite(s->x) || !isfinite(s->y) || !isfinite(s->tam) || !isfinite(s->luz) ||
        !isfinite(s->vida) || !isfinite(s->fase) || s->tam <= 0) return;
    double r = s->color[0], g = s->color[1], b = s->color[2];
    double cx = limitar(s->x * ANCHO, -ANCHO, ANCHO * 2.0);
    double cy = limitar(s->y * ALTO, -ALTO, ALTO * 2.0);
    double tam = limitar(s->tam * ALTO, 1.0, (double)ALTO * 4.0);
    double vida = limitar(s->vida * alpha, 0, 1);
    if (vida <= 0.01) return;
    switch (e->forma) {
        case FORMA_TORRE: {
            double ancho = tam * 0.42;
            double alto = tam * 1.15 * limitar(0.35 + s->vida * 0.65, 0.1, 1);
            double base = cy + alto * 0.42;
            for (int y = 0; y < (int)alto; y++) {
                for (int x = 0; x < (int)ancho; x++) {
                    int px = (int)(cx - ancho / 2) + x;
                    int py = (int)(base - alto) + y;
                    double u = (double)x / (ancho + 0.01);
                    double v = (double)y / (alto + 0.01);
                    int ladrillo = (((int)(y - t * 6) / 4) + ((int)(x + (y / 4 % 2) * 3) / 5)) & 1;
                    double sombra = (0.55 + 0.25 * ladrillo) * (0.55 + 0.45 * u);
                    uint64_t clave = (uint64_t)(uint32_t)px * 73856093ULL ^
                                     (uint64_t)(uint32_t)py * 19349663ULL ^
                                     ((uint64_t)(uint32_t)e->semilla + (uint64_t)(int)(t * 2) * 7ULL);
                    int hueco = ((int)(ruido(clave) * 1000) % 100) < (int)(s->erosion * 14 * s->progreso + 2);
                    if (hueco) continue;
                    color_pixel(fb, px, py, r * sombra + 15, g * sombra + 12, b * sombra + 10,
                                vida * (0.55 + 0.4 * (1 - v)));
                }
            }
            dibujar_linea(fb, cx - ancho / 2, base - alto, cx - ancho / 2, base, r * 1.2, g * 1.2, b * 1.25, vida * 0.8);
            dibujar_linea(fb, cx + ancho / 2, base - alto, cx + ancho / 2, base, r * 1.2, g * 1.2, b * 1.25, vida * 0.8);
            break;
        }
        case FORMA_OLA: {
            double amp = tam * 0.5 * (1 + s->lobs * 0.2);
            double ybase = cy + tam * 0.15;
            for (int capa = 0; capa < 7; capa++) {
                double fase = s->fase + capa * 0.55 + t * (0.8 + capa * 0.15) * (1 + s->lobs * 0.12);
                double amp2 = amp * (1.0 - capa * 0.08) * (0.65 + 0.35 * sin(t * 0.9 + capa));
                double col = 0.55 + capa * 0.07;
                for (int x = 0; x < ANCHO; x++) {
                    double u = (double)x / ANCHO;
                    double y = ybase + sin(u * 9.0 + fase) * amp2 * 0.35 + sin(u * 23.0 - fase * 1.7) * amp2 * 0.12 + (capa - 3) * tam * 0.08;
                    int py = (int)y;
                    double borde = 0.6 + 0.4 * sin(u * PI);
                    color_pixel(fb, x, py, r * col + 12, g * col + 18, b * col + 28, vida * 0.55 * borde);
                    if (capa < 2) color_pixel(fb, x, py + 1, r * 1.15, g * 1.15, b * 1.2, vida * 0.25 * borde);
                }
            }
            break;
        }
        case FORMA_LUZ: {
            double radio = tam * 0.85 * (0.55 + 0.45 * s->luz) * (0.8 + 0.2 * sin(t * 2.2 + s->fase));
            dibujar_brillo(fb, cx, cy, radio, r, g, b, 0.9 * vida);
            dibujar_circulo(fb, cx, cy, radio * 0.16, r * 1.3, g * 1.3, b * 1.3, vida, 1);
            for (int k = 0; k < 6; k++) {
                double a = s->fase + k * PI / 3 + t * 0.35;
                dibujar_linea(fb, cx, cy, cx + cos(a) * radio * 0.75, cy + sin(a) * radio * 0.75,
                              r, g, b, 0.16 * vida * s->luz);
            }
            break;
        }
        case FORMA_ARBOL: {
            int prof = 4 + (e->semilla % 2);
            double len = tam * 0.42 * limitar(s->tam / (e->tam + 0.001), 0.2, 1.5);
            dibujar_arco(fb, e->semilla, cx, cy + tam * 0.45, len, -PI / 2 + sin(t * 1.1 + s->fase) * 0.12,
                         r * 0.55, g * 0.75, b * 0.5, vida * 0.8, prof);
            break;
        }
        case FORMA_NUBE: {
            int n = 26 + (e->semilla % 14);
            double dispersion = 1.0 + (s->erosion + (s->extension - 1) * s->progreso) * 0.9;
            for (int k = 0; k < n; k++) {
                double ox = azar_particula(e->semilla, k, 11);
                double oy = azar_particula(e->semilla, k, 17);
                double vx = sin(t * (0.5 + (k % 5) * 0.17) + s->fase + k) * 0.25;
                double vy = cos(t * (0.4 + (k % 4) * 0.13) + s->fase * 0.7 + k * 1.3) * 0.18;
                double px = cx + (ox * 0.8 * tam + vx * 14 * dispersion);
                double py = cy + (oy * 0.55 * tam + vy * 10 * dispersion);
                double rad = (2.2 + (k % 5) * 0.9) * (0.7 + tam * 0.02);
                dibujar_brillo(fb, px, py, rad * 2.1, r, g, b, vida * 0.34);
                dibujar_circulo(fb, px, py, rad, r * 1.15, g * 1.15, b * 1.15, vida * 0.32, 1);
            }
            break;
        }
        case FORMA_ANILLO: {
            double radio = tam * 0.48 * (0.85 + 0.15 * sin(t * 1.5 + s->fase));
            int segmentos = 64;
            double giro = t * 0.4 + s->fase;
            for (int i = 0; i < segmentos; i++) {
                double a0 = (double)i / segmentos * PI * 2 + giro;
                double a1 = (double)(i + 1) / segmentos * PI * 2 + giro;
                double elipse = 0.72 + 0.28 * sin(t * 0.9 + s->fase);
                double x0 = cx + cos(a0) * radio;
                double y0 = cy + sin(a0) * radio * elipse;
                double x1 = cx + cos(a1) * radio;
                double y1 = cy + sin(a1) * radio * elipse;
                double pulso = 0.6 + 0.4 * sin(a0 * 3 + t * 2 + s->fase);
                dibujar_linea(fb, x0, y0, x1, y1, r * (0.8 + 0.4 * pulso), g * (0.8 + 0.3 * pulso), b, vida * (0.45 + 0.35 * pulso));
            }
            dibujar_circulo(fb, cx, cy, radio * 0.25, r, g, b, vida * 0.35, 0);
            break;
        }
        case FORMA_CRISTAL: {
            int lados = 3 + (e->semilla % 3);
            double radio = tam * 0.55;
            double giro = t * 0.55 * (s->accion == ACC_TRANSFORMAR ? 1.8 : 1.0) + s->fase;
            double vx[8], vy[8];
            for (int i = 0; i < lados; i++) {
                double a = giro + (double)i / lados * PI * 2;
                double rr = radio * (0.75 + 0.25 * sin(a * 2 + e->semilla));
                vx[i] = cx + cos(a) * rr;
                vy[i] = cy + sin(a) * rr * 1.1;
            }
            for (int i = 0; i < lados; i++) {
                int j = (i + 1) % lados;
                dibujar_linea(fb, vx[i], vy[i], vx[j], vy[j], r, g, b, vida * 0.9);
                dibujar_linea(fb, cx, cy, vx[i], vy[i], r * 0.75, g * 0.8, b * 0.9, vida * 0.42);
                for (int k = 0; k < 14; k++) {
                    double u = (double)k / 14;
                    double px = cx + (vx[i] - cx) * u, py = cy + (vy[i] - cy) * u;
                    color_pixel(fb, (int)px, (int)py, r * (0.5 + u * 0.7), g * (0.5 + u * 0.7), b * (0.5 + u * 0.7), vida * 0.22);
                }
            }
            break;
        }
        default:
            break;
    }
}

static void dibujar_reglas_especiales(unsigned char *fb, const Mundo *m, const Estado *est,
                                      const ReglaE *regs, int nregs, double t) {
    for (int k = 0; k < nregs; k++) {
        const ReglaE *r = &regs[k];
        if (r->entidad < 0 || r->entidad >= m->cantidad_entidades) continue;
        const EntidadMundo *e = &m->entidades[r->entidad];
        const Estado *s = &est[r->entidad];
        double cx = s->x * ANCHO, cy = s->y * ALTO;
        if (r->accion == ACC_DESVANECER) {
            int n = 150;
            double ext = s->extension > 1.2 ? 3.0 : 1.0;
            double avance = limitar(t * 0.55 * r->fuerza, 0, 4);
            for (int i = 0; i < n; i++) {
                double u = azar_particula(e->semilla, i, 31);
                double v = azar_particula(e->semilla, i, 37);
                double w = azar_particula(e->semilla, i, 41);
                double dist = (0.1 + pow((double)i / n, 0.65) * 1.1 * ext) * avance * 28;
                double px = cx + u * (s->tam * 28) + v * dist + sin(t * 1.3 + i) * 4;
                double py = cy + w * (s->tam * 20) - fabs(u) * dist * 0.85 + cos(t * 1.1 + i * 0.7) * 3;
                double vida = limitar(1.2 - (double)i / n * 0.9 - t * 0.18, 0.05, 1);
                double rad = 0.7 + (i % 3) * 0.45;
                dibujar_circulo(fb, px, py, rad, s->color[0] * 0.9 + 25, s->color[1] * 0.9 + 22, s->color[2] * 0.85 + 18, vida * 0.55, 1);
            }
        } else if (r->accion == ACC_SONAR) {
            for (int onda = 0; onda < 4; onda++) {
                double fase = fmod(t * (0.45 + r->fuerza * 0.2) + onda * 0.25, 1.0);
                double radio = fase * 70 * (0.6 + r->extension * 0.15);
                double a = (1 - fase) * 0.32 * s->vida;
                int pasos = 72;
                for (int i = 0; i < pasos; i++) {
                    double ang = (double)i / pasos * PI * 2;
                    dibujar_circulo(fb, cx + cos(ang) * radio, cy + sin(ang) * radio, 0.9,
                                    s->color[0], s->color[1], s->color[2], a, 1);
                }
            }
        } else if (r->accion == ACC_PENSAR) {
            for (int eco = 1; eco <= 3; eco++) {
                double atras = t - eco * 0.22;
                if (atras < 0) continue;
                Estado copia = *s;
                copia.x = s->x + sin(atras * 2 + eco) * 0.02 * eco;
                copia.y = s->y + cos(atras * 1.6 + eco) * 0.015 * eco;
                dibujar_entidad(fb, e, &copia, regs, nregs, atras, 0.22 / eco);
            }
        }
    }
}

static void fondo(unsigned char *fb, const Mundo *m, double t) {
    double br = 10, bg = 12, bb = 24;
    for (int i = 0; i < m->cantidad_entidades; i++) {
        br += m->entidades[i].color[0] * 0.035;
        bg += m->entidades[i].color[1] * 0.035;
        bb += m->entidades[i].color[2] * 0.035;
    }
    for (int y = 0; y < ALTO; y++) {
        double v = (double)y / ALTO;
        for (int x = 0; x < ANCHO; x++) {
            double u = (double)x / ANCHO;
            double ond = sin(u * 4.0 + t * 0.35) * sin(v * 3.0 - t * 0.22) * 5.0;
            double dx = u - 0.5, dy = v - 0.5;
            double vign = 1.0 - limitar(sqrt(dx * dx + dy * dy) * 1.15, 0, 0.72);
            unsigned char *p = fb + ((size_t)y * ANCHO + (size_t)x) * 3;
            p[0] = (unsigned char)limitar((br + ond) * (0.55 + 0.45 * (1 - v)) * vign, 0, 255);
            p[1] = (unsigned char)limitar((bg + ond * 0.8) * (0.55 + 0.45 * (1 - v)) * vign, 0, 255);
            p[2] = (unsigned char)limitar((bb + ond * 0.6) * (0.6 + 0.5 * (1 - v)) * vign, 0, 255);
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

static double aporte_regla(const ReglaE *r, const EntidadMundo *e, double t) {
    double f = (double)r->frecuencia;
    double a = r->fuerza;
    double x = 0;
    switch (r->accion) {
        case ACC_DESVANECER: {
            double caida = 1.0 - t * 0.35 * r->fuerza;
            if (caida < 0.08) caida = 0.08;
            double env = exp(-t * 1.15 * r->fuerza);
            uint64_t clave = (uint64_t)(int64_t)(t * 44100.0) + (uint64_t)(uint32_t)e->semilla * 977ULL +
                             (uint64_t)(uint32_t)r->frecuencia * 31ULL;
            double n = ruido(clave);
            x = (sin(2 * PI * f * caida * t) * 0.65 + n * 0.55) * env;
            break;
        }
        case ACC_NACER: {
            double crece = limitar(t * 0.9 * r->fuerza, 0, 1);
            x = sin(2 * PI * f * (0.6 + crece * 0.7) * t) * crece * 0.8;
            break;
        }
        case ACC_MOVER: {
            double lfo = 0.65 + 0.35 * sin(2 * PI * 1.1 * t + e->fase);
            x = sin(2 * PI * f * t + sin(2 * PI * 0.7 * t) * 1.8) * lfo * 0.7;
            break;
        }
        case ACC_ONDULAR: {
            double lfo = 0.55 + 0.45 * sin(2 * PI * 0.55 * t + e->fase);
            uint64_t clave = (uint64_t)(int64_t)(t * 44100.0) + (uint64_t)(uint32_t)e->semilla * 31ULL;
            double n = ruido(clave);
            x = (sin(2 * PI * f * t + sin(2 * PI * 1.3 * t) * 0.9) * 0.7 + n * 0.12) * lfo;
            break;
        }
        case ACC_BRILLAR: {
            double trem = 0.55 + 0.45 * sin(2 * PI * 4.5 * t + e->fase);
            x = (sin(2 * PI * f * 2.0 * t) * 0.55 + sin(2 * PI * f * 3.01 * t) * 0.3 + sin(2 * PI * f * 4.5 * t) * 0.15) * trem * 0.7;
            break;
        }
        case ACC_SONAR: {
            double pulso = 0.45 + 0.55 * fabs(sin(2 * PI * 2.6 * t + e->fase));
            x = (sin(2 * PI * f * t) + 0.45 * sin(2 * PI * f * 2 * t) + 0.25 * sin(2 * PI * f * 3 * t) + 0.12 * sin(2 * PI * f * 4 * t)) * pulso * 0.55;
            break;
        }
        case ACC_UNIR: {
            double f1 = f * (1.0 + 0.12 * exp(-t));
            double f2 = f * 1.5 * (1.0 - 0.12 * exp(-t));
            x = (sin(2 * PI * f1 * t) + sin(2 * PI * f2 * t)) * 0.42;
            break;
        }
        case ACC_SEPARAR: {
            double f1 = f * (1.0 - 0.15 * t);
            double f2 = f * (1.5 + 0.3 * t);
            uint64_t clave = (uint64_t)(int64_t)(t * 44100.0) + (uint64_t)(uint32_t)e->semilla * 71ULL;
            double n = ruido(clave);
            x = (sin(2 * PI * f1 * t) + sin(2 * PI * f2 * t) + n * 0.25) * 0.38;
            break;
        }
        case ACC_TRANSFORMAR: {
            double glide = f * (1.0 + 0.35 * sin(2 * PI * 0.75 * t + e->fase));
            x = sin(2 * PI * glide * t) * 0.65;
            break;
        }
        case ACC_PENSAR: {
            double eco = t > 0.24 ? sin(2 * PI * f * (t - 0.24)) * 0.5 : 0.0;
            x = (sin(2 * PI * f * t) * 0.55 + eco) * 0.8;
            break;
        }
        case ACC_CAUSAR: {
            double pulso = 0.5 + 0.5 * sin(2 * PI * 0.9 * t);
            x = (sin(2 * PI * f * 0.5 * t) * 0.8 + sin(2 * PI * f * 0.25 * t) * 0.4) * pulso * 0.8;
            break;
        }
        case ACC_SER:
            x = sin(2 * PI * f * 0.75 * t) * 0.45;
            break;
        default:
            x = 0;
            break;
    }
    return x * a;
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

static void renderizar_cuadro(const Mundo *m, const ReglaE *regs, int nregs, int cuadro, unsigned char *fb) {
    double duracion = (double)m->muestras / 44100.0;
    if (duracion <= 0) duracion = 1;
    double t = (double)cuadro / (double)(m->cuadros > 0 ? m->cuadros : 1) * duracion;
    Estado est[MUNDO_MAX_ENTIDADES];
    preparar_estado(m, regs, nregs, t, est);
    fondo(fb, m, t);
    for (int i = 0; i < m->cantidad_entidades; i++) dibujar_entidad(fb, &m->entidades[i], &est[i], regs, nregs, t, 1.0);
    dibujar_reglas_especiales(fb, m, est, regs, nregs, t);
}

int escena_cuadro(const Mundo *m, int cuadro, unsigned char *fb) {
    if (!m || !fb || cuadro < 0 || m->cuadros <= 0) return -1;
    if (m->cantidad_entidades < 0 || m->cantidad_entidades > MUNDO_MAX_ENTIDADES) return -1;
    if (m->cantidad_reglas < 0 || m->cantidad_reglas > MUNDO_MAX_REGLAS) return -1;
    ReglaE regs[MUNDO_MAX_REGLAS];
    int nregs = cargar_reglas(m, regs);
    renderizar_cuadro(m, regs, nregs, cuadro % m->cuadros, fb);
    return 0;
}

int escena_audio(const Mundo *m, unsigned char *pcm) {
    if (!m || !pcm || m->muestras < 0 || m->muestras > 44100 * 60) return -1;
    if (m->cantidad_entidades < 0 || m->cantidad_entidades > MUNDO_MAX_ENTIDADES) return -1;
    if (m->cantidad_reglas < 0 || m->cantidad_reglas > MUNDO_MAX_REGLAS) return -1;
    ReglaE regs[MUNDO_MAX_REGLAS];
    int nregs = cargar_reglas(m, regs);
    double duracion = (double)m->muestras / 44100.0;
    if (duracion <= 0) duracion = 1;
    for (int i = 0; i < m->muestras; i++) {
        double t = (double)i / 44100.0;
        double muestra = 0;
        for (int k = 0; k < nregs; k++) {
            const ReglaE *r = &regs[k];
            if (r->entidad < 0 || r->entidad >= m->cantidad_entidades) continue;
            muestra += aporte_regla(r, &m->entidades[r->entidad], t);
        }
        muestra /= (1.0 + nregs * 0.58);
        if (m->cantidad_entidades > 0) {
            double f = 90.0 + (m->entidades[0].semilla % 70);
            muestra += sin(2 * PI * f * t) * 0.05;
        }
        double env = 1.0;
        if (t < 0.06) env = t / 0.06;
        else if (t > duracion - 0.12) env = (duracion - t) / 0.12;
        if (env < 0) env = 0;
        muestra *= env;
        muestra = muestra / (1.0 + fabs(muestra));
        int16_t s = (int16_t)(limitar(muestra * 29000.0, -32767, 32767));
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
        renderizar_cuadro(m, regs, nregs, cuadro, fb);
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
