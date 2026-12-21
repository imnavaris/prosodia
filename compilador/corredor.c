#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
int obra_generar_desde_texto(const char *texto, const char *salida);
int obra_generar_desde_ir(const unsigned char *ir,size_t n,const char *salida,int tick,int an,int al,uint32_t semilla);
int main(int argc,char**argv){
    FILE*f=fopen("/proc/self/exe","rb"); long n; uint8_t*d; const char*m="PROSODIA_OBRA\n"; const char*ir="PROSODIA_IR1\n"; size_t lm=strlen(m),li=strlen(ir),i; const char*salida=argc>2&&!strcmp(argv[1],"-o")?argv[2]:"obra.ppm";
    if(!f) return 1;
    fseek(f,0,SEEK_END); n=ftell(f); fseek(f,0,SEEK_SET);
    if(n<=0){ fclose(f); return 1; }
    d=malloc((size_t)n); if(!d||fread(d,1,(size_t)n,f)!=(size_t)n){ free(d); fclose(f); return 1; }
    fclose(f);
    for(i=(size_t)n-lm;;i--){ if(!memcmp(d+i,m,lm)){
        size_t j; for(j=i;j>li;j--){ if(!memcmp(d+j-li,ir,li)){
            int r=obra_generar_desde_ir(d+j,(size_t)(i-j),salida,0,768,512,0);
            free(d); if(r<0){ fprintf(stderr,"No se pudo escribir %s\n",salida); return 1; }
            fprintf(stderr,"prosodia: %d palabras activas -> %s\n",r,salida); return 0;
        }}
        { char*t=malloc((size_t)n-i-lm+1); int r; if(!t) break; memcpy(t,d+i+lm,(size_t)n-i-lm); t[(size_t)n-i-lm]=0; r=obra_generar_desde_texto(t,salida); free(t); free(d); if(r<0){ fprintf(stderr,"No se pudo escribir %s\n",salida); return 1; } fprintf(stderr,"prosodia: %d palabras activas -> %s\n",r,salida); return 0; }
    } if(i==0) break; }
    free(d); return 1;
}
