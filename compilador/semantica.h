#ifndef PROSODIA_SEMANTICA_H
#define PROSODIA_SEMANTICA_H
#include <stddef.h>
typedef enum { DOMINIO_NINGUNO=0,DOMINIO_AGUA,DOMINIO_FUEGO,DOMINIO_AIRE,DOMINIO_TIERRA,DOMINIO_LUZ,DOMINIO_SOMBRA,DOMINIO_CUERPO,DOMINIO_EMOCION,DOMINIO_MOVIMIENTO,DOMINIO_TIEMPO,DOMINIO_SONIDO,DOMINIO_FORMA,DOMINIO_VIDA,DOMINIO_MUERTE } dominio_poetico;
typedef enum { CLASE_NINGUNA=0,CLASE_SUSTANTIVO,CLASE_VERBO,CLASE_ADJETIVO,CLASE_ADVERBIO,CLASE_OTRO } clase_palabra;
typedef enum { NUMERO_INDEFINIDO=0,NUMERO_SINGULAR,NUMERO_PLURAL } numero_palabra;
typedef enum { EF_NINGUNO=0,EF_LUZ,EF_OSCURO,EF_CALMA,EF_CAOS,EF_ENERGIA,EF_NIEBLA,EF_ACUARELA,EF_TINTA,EF_NEON,EF_OLEO,EF_DERIVA,EF_CENTRO,EF_CICLO } efecto_poetico;
typedef struct { dominio_poetico dominio; clase_palabra clase; numero_palabra numero; int intensidad; unsigned char efecto; } rasgos_poeticos;
rasgos_poeticos clasificar_palabra(const char *palabra);
rasgos_poeticos clasificar_palabra_poetica(const char *palabra);
const char *nombre_dominio_poetico(dominio_poetico d);
const char *nombre_clase_palabra(clase_palabra c);
const char *nombre_numero_palabra(numero_palabra n);
#endif