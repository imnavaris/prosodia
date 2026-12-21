#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
cat > /tmp/prosodia_cache.c << 'C'
#include <stdio.h>
#include <string.h>
int obra_generar_desde_texto_tick_tamano_semilla(const char *t,const char *s,int tick,int an,int al,unsigned int sem);
static int cmp(const char*a,const char*b){ FILE*fa=fopen(a,"rb"),*fb=fopen(b,"rb"); int x,y,same=1; if(!fa||!fb) return -1; while((x=fgetc(fa))!=EOF){ y=fgetc(fb); if(x!=y){ same=0; break; } } fclose(fa); fclose(fb); return same; }
int main(void){
    if(obra_generar_desde_texto_tick_tamano_semilla("luz mar oscurece","/tmp/ka.ppm",0,160,100,3)<0) return 1;
    if(obra_generar_desde_texto_tick_tamano_semilla("luz mar oscurece","/tmp/kb.ppm",0,160,100,3)<0) return 1;
    if(cmp("/tmp/ka.ppm","/tmp/kb.ppm")!=1) return 2;
    if(obra_generar_desde_texto_tick_tamano_semilla("tierra fuego","/tmp/kc.ppm",0,160,100,3)<0) return 1;
    if(cmp("/tmp/ka.ppm","/tmp/kc.ppm")==1) return 3;
    return 0;
}
C
gcc -std=c11 -O2 -Wall -Wextra -Werror /tmp/prosodia_cache.c compilador/obra.c compilador/semantica_poetica.c compilador/texto.c -lm -o /tmp/prosodia_cache
/tmp/prosodia_cache
rm -f /tmp/prosodia_cache /tmp/prosodia_cache.c /tmp/ka.ppm /tmp/kb.ppm /tmp/kc.ppm