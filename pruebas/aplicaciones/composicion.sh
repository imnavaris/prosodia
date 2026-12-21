#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
cat > /tmp/prosodia_comp.c << 'C'
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
int obra_generar_desde_texto_tick_tamano_semilla(const char *t,const char *s,int tick,int an,int al,unsigned int sem);
static int diff(const char*a,const char*b){ FILE*fa=fopen(a,"rb"),*fb=fopen(b,"rb"); int ca,cb,d=0; if(!fa||!fb){ if(fa)fclose(fa); if(fb)fclose(fb); return -1; } while((ca=fgetc(fa))!=EOF && (cb=fgetc(fb))!=EOF) if(ca!=cb) d++; fclose(fa); fclose(fb); return d; }
int main(void){
    if(obra_generar_desde_texto_tick_tamano_semilla("miedo luz","/tmp/c1.ppm",0,160,100,7)<0) return 1;
    if(obra_generar_desde_texto_tick_tamano_semilla("luz miedo","/tmp/c2.ppm",0,160,100,7)<0) return 1;
    if(diff("/tmp/c1.ppm","/tmp/c2.ppm")==0) return 2;
    if(obra_generar_desde_texto_tick_tamano_semilla("agua agua agua","/tmp/c3.ppm",0,160,100,7)<0) return 1;
    if(obra_generar_desde_texto_tick_tamano_semilla("agua, agua, agua","/tmp/c4.ppm",0,160,100,7)<0) return 1;
    if(diff("/tmp/c3.ppm","/tmp/c4.ppm")==0) return 3;
    return 0;
}
C
gcc -std=c11 -O2 -Wall -Wextra -Werror /tmp/prosodia_comp.c compilador/obra.c compilador/semantica_poetica.c compilador/texto.c -lm -o /tmp/prosodia_comp
/tmp/prosodia_comp
rm -f /tmp/prosodia_comp /tmp/prosodia_comp.c /tmp/c1.ppm /tmp/c2.ppm /tmp/c3.ppm /tmp/c4.ppm
