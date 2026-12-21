#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "texto.h"

typedef unsigned char u8;

extern const u8 corredor_inicio[];
extern const u8 corredor_fin[];

int obra_generar_desde_texto(const char *texto, const char *salida);
int obra_generar_desde_texto_tick(const char *texto, const char *salida, int tick);
int obra_generar_desde_texto_tick_tamano(const char *texto, const char *salida, int tick, int an, int al);

static u8 *leer_archivo(const char *ruta, size_t *largo) {
    FILE *f = fopen(ruta, "rb");
    long n;
    u8 *buf;
    size_t leido;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return NULL; }
    buf = malloc((size_t)n + 1);
    if (!buf) { fclose(f); return NULL; }
    leido = fread(buf, 1, (size_t)n, f);
    fclose(f);
    buf[leido] = 0;
    *largo = leido;
    return buf;
}

static int ejecutar_programa(const char *entrada, const char *salida, int an, int al) {
    size_t largo = 0;
    u8 *texto = leer_archivo(entrada, &largo);
    int n;
    if (!texto) {
        fprintf(stderr, "No se pudo leer %s\n", entrada);
        return 1;
    }
    n = obra_generar_desde_texto_tick_tamano((const char *)texto, salida, 0, an, al);
    free(texto);
    if (n < 0) { fprintf(stderr, "No se pudo escribir %s\n", salida); return 1; }
    fprintf(stderr, "prosodia: %d palabras -> %s\n", n, salida);
    return 0;
}

static int compilar_a_archivo(const char *entrada, const char *salida) {
    size_t largo;
    u8 *texto = leer_archivo(entrada, &largo);
    size_t tam_corredor;
    size_t marca_largo;
    const char *marca = "PROSODIA_OBRA\n";
    FILE *f;
    if (!texto) {
        fprintf(stderr, "No se pudo leer %s\n", entrada);
        return 1;
    }
    tam_corredor = (size_t)(corredor_fin - corredor_inicio);
    marca_largo = strlen(marca);
    f = fopen(salida, "wb");
    if (!f) {
        fprintf(stderr, "No se pudo escribir %s\n", salida);
        free(texto);
        return 1;
    }
    fwrite(corredor_inicio, 1, tam_corredor, f);
    fwrite(marca, 1, marca_largo, f);
    fwrite(texto, 1, largo, f);
    if (fclose(f) != 0) { free(texto); fprintf(stderr, "No se pudo escribir %s\n", salida); return 1; }
    chmod(salida, 0755);
    free(texto);
    fprintf(stderr, "prosodia: compilado -> %s\n", salida);
    return 0;
}

static int analizar_poema(const char *entrada) {
    size_t largo = 0;
    u8 *texto = leer_archivo(entrada, &largo);
    size_t i = 0;
    size_t palabras = 0;
    if (!texto) {
        fprintf(stderr, "No se pudo leer %s\n", entrada);
        return 1;
    }
    while (i < largo) {
        while (i < largo && !prosodia_es_letra(texto[i])) i++;
        if (i >= largo) break;
        while (i < largo && prosodia_es_letra(texto[i])) i++;
        palabras++;
    }
    printf("POEMA %zu palabras\n", palabras);
    free(texto);
    return 0;
}

static int hexv(int c){ if(c>='0'&&c<='9') return c-'0'; if(c>='a'&&c<='f') return c-'a'+10; if(c>='A'&&c<='F') return c-'A'+10; return -1; }
static void decodificar(char *d,const char *s,size_t n){ size_t i=0,j=0; while(i<n && j<8191){ if(s[i]=='%' && i+2<n){ int a=hexv(s[i+1]), b=hexv(s[i+2]); if(a>=0&&b>=0){ d[j++]=(char)(a*16+b); i+=3; continue; } } d[j++]= (s[i]=='+') ? ' ' : s[i]; i++; } d[j]=0; }

static void enviar_todo(int c,const void *b,size_t n){ const unsigned char *p=b; while(n>0){ ssize_t w=write(c,p,n); if(w<=0) break; p+=w; n-=(size_t)w; } }

static void servir_vivo(void){
    int s=socket(AF_INET,SOCK_STREAM,0), c; struct sockaddr_in a; int uno=1;
    static const char html[] =
        "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nConnection: close\r\n\r\n"
        "<!doctype html><html><head><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
        "<title>Prosodia vivo</title><style>"
        "body{margin:0;background:#111;color:#eee;font:16px/1.5 Georgia,serif;display:grid;grid-template-columns:1fr 1fr;min-height:100vh}"
        "textarea{width:100%;height:100vh;border:0;outline:0;resize:none;padding:24px;background:#141414;color:#f2f2f2;font:20px/1.7 Georgia,serif;box-sizing:border-box}"
        "#p{display:flex;align-items:center;justify-content:center;background:#0b0b0b;padding:16px;box-sizing:border-box}"
        "canvas{max-width:100%;max-height:95vh;box-shadow:0 10px 40px rgba(0,0,0,.5);background:#000}"
        "@media(max-width:900px){body{grid-template-columns:1fr}textarea{height:40vh}#p{min-height:50vh}}"
        "</style></head><body>"
        "<textarea id=t placeholder='Escribí tu poema acá...'></textarea>"
        "<div id=p><canvas id=c></canvas></div>"
        "<script>const t=document.getElementById('t'),cv=document.getElementById('c'),cx=cv.getContext('2d');let tm,ult='',tick=0,busy=false,pend=false;async function r(force){const v=t.value;if(!force&&v===ult)return;ult=v;if(busy){pend=true;return;}busy=true;try{const b=await fetch('/render?p='+encodeURIComponent(v)+'&t='+(tick++));const a=await b.arrayBuffer();const d=new Uint8Array(a);if(d.length<16||d[0]!=80)return;let p=0;function nl(){let s='';while(p<d.length&&d[p]!=10)s+=String.fromCharCode(d[p++]);p++;return s;}nl();const wh=nl().trim().split(/\\s+/);const w=+wh[0],h=+wh[1];nl();if(cv.width!==w||cv.height!==h){cv.width=w;cv.height=h;}const im=cx.createImageData(w,h);for(let j=0;j<im.data.length&&p<d.length;j+=4){im.data[j]=d[p++];im.data[j+1]=d[p++];im.data[j+2]=d[p++];im.data[j+3]=255;}cx.putImageData(im,0,0);}finally{busy=false;if(pend){pend=false;r(true);}}}t.addEventListener('input',()=>{clearTimeout(tm);tm=setTimeout(()=>r(false),120);});setInterval(()=>r(true),220);r(true);</script>"
        "</body></html>";
    if(s<0){ perror("socket"); return; }
    setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&uno,sizeof(uno));
    memset(&a,0,sizeof(a)); a.sin_family=AF_INET; a.sin_addr.s_addr=htonl(INADDR_LOOPBACK); a.sin_port=htons(8787);
    if(bind(s,(struct sockaddr*)&a,sizeof(a))<0){ perror("bind"); close(s); return; }
    if(listen(s,8)<0){ perror("listen"); close(s); return; }
    printf("Prosodia vivo en http://127.0.0.1:8787\n");
    while((c=accept(s,NULL,NULL))>=0){
        char req[16384]; size_t rn=0; char poema[8192]; int tick=0, an=768, al=512; poema[0]=0;
        struct timeval tv; tv.tv_sec=2; tv.tv_usec=0; setsockopt(c,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv));
        while(rn+1<sizeof(req)){
            ssize_t n=read(c,req+rn,sizeof(req)-1-rn);
            if(n<=0) break;
            rn+=(size_t)n; req[rn]=0;
            if(strstr(req,"\r\n\r\n")) break;
        }
        if(rn==0){ close(c); continue; }
        req[rn]=0;
        if(strncmp(req,"GET /render?p=",14)==0){
            const char *q=req+14; const char *e=q;
            while(*e && *e!=' ' && *e!='\r' && *e!='\n') e++;
            { const char *p=q; while(p<e){
                const char *amp=memchr(p,'&',(size_t)(e-p));
                size_t len=amp?(size_t)(amp-p):(size_t)(e-p);
                if(len>=2 && p[0]=='p' && p[1]=='=') decodificar(poema,p+2,len-2);
                else if(len>=2 && p[0]=='t' && p[1]=='='){ char tmp[16]; size_t l=len-2; if(l>15) l=15; memcpy(tmp,p+2,l); tmp[l]=0; tick=atoi(tmp); }
                else if(len>=2 && p[0]=='w' && p[1]=='='){ char tmp[16]; size_t l=len-2; if(l>15) l=15; memcpy(tmp,p+2,l); tmp[l]=0; an=atoi(tmp); }
                else if(len>=2 && p[0]=='h' && p[1]=='='){ char tmp[16]; size_t l=len-2; if(l>15) l=15; memcpy(tmp,p+2,l); tmp[l]=0; al=atoi(tmp); }
                if(!amp) break;
                p=amp+1;
              } }
            if(tick<0) tick=0;
            if(an<128||an>1600) an=768;
            if(al<96||al>1200) al=512;
            obra_generar_desde_texto_tick_tamano(poema,"/tmp/prosodia_vivo.ppm",tick,an,al);
            { size_t l=0; u8 *ppm=leer_archivo("/tmp/prosodia_vivo.ppm",&l); char h[160]; int hl;
              if(ppm){ hl=snprintf(h,sizeof(h),"HTTP/1.1 200 OK\r\nContent-Type: image/x-portable-pixmap\r\nContent-Length: %zu\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n",l); enviar_todo(c,h,(size_t)hl); enviar_todo(c,ppm,l); free(ppm); }
              else { const char *err="HTTP/1.1 500 ERR\r\nConnection: close\r\n\r\n"; enviar_todo(c,err,strlen(err)); }
            }
        } else if(strncmp(req,"GET / ",6)==0 || strncmp(req,"GET / HTTP",10)==0) {
            enviar_todo(c,html,strlen(html));
        } else {
            const char *nf="HTTP/1.1 404 Not Found\r\nConnection: close\r\nContent-Length: 0\r\n\r\n";
            enviar_todo(c,nf,strlen(nf));
        }
        close(c);
    }
    close(s);
}

int main(int argc, char **argv) {
    const char *entrada = NULL;
    const char *salida = "obra.ppm";
    int i, an=768, al=512;
    if (argc < 2) {
        fprintf(stderr, "Uso: prosodia <ejecutar|compilar|analizar|vivo|version> poema.prs [-o salida] [-s 768x512]\n");
        return 1;
    }
    if (strcmp(argv[1], "version") == 0) {
        printf("Prosodia 0.1\n");
        return 0;
    }
    for (i = 2; i < argc; i++) {
        if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) salida = argv[++i];
        else if (strcmp(argv[i], "-s") == 0 && i + 1 < argc) { if(sscanf(argv[++i], "%dx%d", &an, &al) != 2){ fprintf(stderr, "Tamano invalido\n"); return 1; } }
        else if (!entrada) entrada = argv[i];
    }
    if (strcmp(argv[1], "ejecutar") == 0) {
        if (!entrada) { fprintf(stderr, "Falta entrada\n"); return 1; }
        return ejecutar_programa(entrada, salida, an, al);
    }
    if (strcmp(argv[1], "compilar") == 0) {
        if (!entrada) { fprintf(stderr, "Falta entrada\n"); return 1; }
        if (argc < 4) salida = "obra";
        return compilar_a_archivo(entrada, salida);
    }
    if (strcmp(argv[1], "analizar") == 0) {
        if (!entrada) { fprintf(stderr, "Falta entrada\n"); return 1; }
        return analizar_poema(entrada);
    }
    if (strcmp(argv[1], "vivo") == 0) {
        servir_vivo();
        return 0;
    }
    fprintf(stderr, "Orden desconocida: %s\n", argv[1]);
    return 1;
}
