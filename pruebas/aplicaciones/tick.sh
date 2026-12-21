#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
cat > /tmp/prosodia_tick_test.c << 'C'
#include <stdio.h>
int obra_generar_desde_texto_tick_tamano(const char *t,const char *s,int tick,int an,int al);
int main(void){
    const char *p="el miedo baila en la noche y el tiempo es azaroso";
    if(obra_generar_desde_texto_tick_tamano(p,"/tmp/p_tick_a.ppm",7,320,200)<0) return 1;
    if(obra_generar_desde_texto_tick_tamano(p,"/tmp/p_tick_b.ppm",7,320,200)<0) return 1;
    return 0;
}
C
gcc -std=c11 -O2 -Wall -Wextra -Werror /tmp/prosodia_tick_test.c compilador/obra.c compilador/semantica_poetica.c compilador/texto.c -lm -o /tmp/prosodia_tick_test
/tmp/prosodia_tick_test
cmp -s /tmp/p_tick_a.ppm /tmp/p_tick_b.ppm
rm -f /tmp/prosodia_tick_test /tmp/prosodia_tick_test.c /tmp/p_tick_a.ppm /tmp/p_tick_b.ppm
