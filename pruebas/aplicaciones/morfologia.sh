#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
cat > /tmp/prosodia_morf.c << 'C'
#include <stdio.h>
#include "semantica.h"
static int fallos=0;
static void ok(int cond, const char *q){ if(!cond){ printf("FALLO: %s\n", q); fallos++; } }
int main(void){
    rasgos_poeticos r, a;
    r=clasificar_palabra("rapidamente"); ok(r.clase==CLASE_ADVERBIO, "rapidamente adverbio");
    r=clasificar_palabra("caminando"); ok(r.clase==CLASE_VERBO, "caminando verbo");
    r=clasificar_palabra("corriendo"); ok(r.clase==CLASE_VERBO, "corriendo verbo");
    r=clasificar_palabra("mar"); ok(r.dominio==DOMINIO_AGUA && r.clase==CLASE_SUSTANTIVO, "mar agua sustantivo");
    r=clasificar_palabra("flor"); ok(r.dominio==DOMINIO_TIERRA, "flor tierra");
    r=clasificar_palabra("bellisimo"); ok(r.intensidad>=2, "bellisimo aumentativo");
    r=clasificar_palabra("perrito"); ok(r.intensidad==0, "perrito diminutivo minimiza");
    r=clasificar_palabra("grandote"); ok(r.intensidad==2, "grandote aumentativo");
    { char latin[]={'c','o','r','a','z','\xF3','n',0}; r=clasificar_palabra(latin); ok(r.dominio==DOMINIO_CUERPO, "latin-1 omega plegado"); }
    r=clasificar_palabra("casas"); ok(r.numero==NUMERO_PLURAL, "casas plural");
    r=clasificar_palabra("mes"); ok(r.numero!=NUMERO_PLURAL, "mes no plural");
    a=clasificar_palabra("corazon"); r=clasificar_palabra("corazon"); ok(a.dominio==r.dominio && a.intensidad==r.intensidad, "corazon estable");
    r=clasificar_palabra("baila"); ok(r.dominio==DOMINIO_MOVIMIENTO && r.efecto==EF_DERIVA, "baila movimiento deriva");
    r=clasificar_palabra("neon"); ok(r.efecto==EF_NEON, "neon efecto neon");
    r=clasificar_palabra("agua"); ok(r.dominio==DOMINIO_AGUA, "agua dominio");
    r=clasificar_palabra("casa"); ok(r.dominio!=DOMINIO_MOVIMIENTO, "casa no movimiento");
    r=clasificar_palabra("martes"); ok(r.dominio!=DOMINIO_AGUA, "martes no agua");
    return fallos?1:0;
}
C
gcc -std=c11 -O2 -Wall -Wextra -Werror -Icompilador /tmp/prosodia_morf.c compilador/semantica_poetica.c -o /tmp/prosodia_morf
/tmp/prosodia_morf
rm -f /tmp/prosodia_morf /tmp/prosodia_morf.c