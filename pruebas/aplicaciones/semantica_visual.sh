#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
cat > /tmp/prosodia_semvis.c << 'C'
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
int obra_generar_desde_texto_tick_tamano_semilla(const char *t,const char *s,int tick,int an,int al,unsigned int sem);
static double lum(const char *p){ FILE*f=fopen(p,"rb"); unsigned char h[64]; int w=0,hh=0,maxv=0; unsigned char *buf; size_t n; double s=0; if(!f) return -1; if(fscanf(f,"%2s",h)!=1) {fclose(f); return -1;} if(fscanf(f,"%d%d%d",&w,&hh,&maxv)!=3){fclose(f); return -1;} fgetc(f); n=(size_t)w*(size_t)hh*3; buf=(unsigned char*)malloc(n); if(!buf){fclose(f); return -1;} if(fread(buf,1,n,f)!=n){free(buf);fclose(f); return -1;} fclose(f); for(size_t i=0;i+2<n;i+=3) s += (0.2126*buf[i] + 0.7152*buf[i+1] + 0.0722*buf[i+2]); free(buf); return s/(double)(w*hh); }
int main(void){
    double a,b,c,d;
    if(obra_generar_desde_texto_tick_tamano_semilla("luz luz luz brillo","/tmp/luz.ppm",0,160,100,7)<0) return 1;
    if(obra_generar_desde_texto_tick_tamano_semilla("miedo sombra noche oscuridad","/tmp/osc.ppm",0,160,100,7)<0) return 1;
    a=lum("/tmp/luz.ppm"); b=lum("/tmp/osc.ppm");
    if(!(a>b+5.0)) return 2;
    if(obra_generar_desde_texto_tick_tamano_semilla("baila gira corre salta vuela","/tmp/m1.ppm",1,160,100,9)<0) return 1;
    if(obra_generar_desde_texto_tick_tamano_semilla("baila gira corre salta vuela","/tmp/m2.ppm",8,160,100,9)<0) return 1;
    c=lum("/tmp/m1.ppm"); d=lum("/tmp/m2.ppm");
    /* frames distintos por tick */
    { FILE*f1=fopen("/tmp/m1.ppm","rb"),*f2=fopen("/tmp/m2.ppm","rb"); int same=1; int x,y; if(!f1||!f2) return 3; while((x=fgetc(f1))!=EOF && (y=fgetc(f2))!=EOF){ if(x!=y){ same=0; break; } } if(f1) fclose(f1); if(f2) fclose(f2); if(same) return 4; }
    (void)c; (void)d;
    return 0;
}
C
gcc -std=c11 -O2 -Wall -Wextra -Werror /tmp/prosodia_semvis.c compilador/obra.c compilador/semantica_poetica.c compilador/texto.c -lm -o /tmp/prosodia_semvis
/tmp/prosodia_semvis
rm -f /tmp/prosodia_semvis /tmp/prosodia_semvis.c /tmp/luz.ppm /tmp/osc.ppm /tmp/m1.ppm /tmp/m2.ppm
