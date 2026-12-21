#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

typedef enum { DOMINIO_NINGUNO=0,DOMINIO_AGUA,DOMINIO_FUEGO,DOMINIO_AIRE,DOMINIO_TIERRA,DOMINIO_LUZ,DOMINIO_SOMBRA,DOMINIO_CUERPO,DOMINIO_EMOCION,DOMINIO_MOVIMIENTO,DOMINIO_TIEMPO,DOMINIO_SONIDO,DOMINIO_FORMA,DOMINIO_VIDA,DOMINIO_MUERTE } dominio_poetico;
typedef enum { CLASE_NINGUNA=0,CLASE_SUSTANTIVO,CLASE_VERBO,CLASE_ADJETIVO,CLASE_ADVERBIO,CLASE_OTRO } clase_palabra;
typedef enum { NUMERO_INDEFINIDO=0,NUMERO_SINGULAR,NUMERO_PLURAL } numero_palabra;
typedef struct { dominio_poetico dominio; clase_palabra clase; numero_palabra numero; int intensidad; } rasgos_poeticos;
rasgos_poeticos clasificar_palabra(const char *palabra);

typedef struct { float x,y,vx,vy,r,vida; unsigned char cr,cg,cb; dominio_poetico d; } P;
typedef struct { P p[4096]; int n; float g,v,l,o,cx,cy,z; uint32_t s; unsigned char px[256][256][3]; } E;

static uint32_t R(E *e){ uint32_t x=e->s?e->s:1; x^=x<<13; x^=x>>17; x^=x<<5; return e->s=x; }
static float rf(E *e,float a,float b){ return a+((float)(R(e)%10000)/10000.0f)*(b-a); }
static void pon(E *e,int x,int y,int r,int g,int b,int a){ unsigned char *q; int sx=(int)((x-e->cx)*e->z+128), sy=(int)((y-e->cy)*e->z+128); if((unsigned)sx>255||(unsigned)sy>255) return; q=e->px[sy][sx]; q[0]=(unsigned char)((q[0]*(100-a)+r*a)/100); q[1]=(unsigned char)((q[1]*(100-a)+g*a)/100); q[2]=(unsigned char)((q[2]*(100-a)+b*a)/100); }
static void cir(E *e,int cx,int cy,int ra,int r,int g,int b,int a){ int y,x,rr=ra<1?1:ra; for(y=cy-rr;y<=cy+rr;y++) for(x=cx-rr;x<=cx+rr;x++) if((x-cx)*(x-cx)+(y-cy)*(y-cy)<=rr*rr) pon(e,x,y,r,g,b,a); }

static void pal(E *e,const char *w,int idx){
    rasgos_poeticos r=clasificar_palabra(w); int i,c=1+(r.numero==NUMERO_PLURAL?6+r.intensidad*2:0)+(r.clase==CLASE_VERBO?4:0); uint32_t h=2166136261u; const char *q=w;
    while(*q){ h^=(unsigned char)*q++; h*=16777619u; }
    for(i=0;i<c;i++){
        P p; memset(&p,0,sizeof(p)); p.x=rf(e,10,245); p.y=rf(e,10,245); p.vx=rf(e,-1,1); p.vy=rf(e,-1,1); p.r=2.0f+r.intensidad+rf(e,0,3); p.vida=40.0f+(float)(h%120); p.d=r.dominio;
        if(r.dominio==DOMINIO_AGUA){ p.cr=50;p.cg=120;p.cb=220;p.y=rf(e,120,245);p.vx=rf(e,-1.5f,1.5f);p.vy=rf(e,-.2f,.2f); }
        else if(r.dominio==DOMINIO_FUEGO){ p.cr=240;p.cg=110;p.cb=30;p.y=rf(e,140,245);p.vy=rf(e,-2.5f,-.5f); }
        else if(r.dominio==DOMINIO_AIRE){ p.cr=180;p.cg=220;p.cb=255;p.vx+=2;p.vy=rf(e,-.3f,.3f); }
        else if(r.dominio==DOMINIO_TIERRA){ p.cr=90;p.cg=150;p.cb=70;p.y=rf(e,150,245);p.vy=rf(e,-.1f,.1f); }
        else if(r.dominio==DOMINIO_LUZ){ p.cr=255;p.cg=240;p.cb=160;p.r+=4;e->l+=.05f; }
        else if(r.dominio==DOMINIO_SOMBRA||r.dominio==DOMINIO_MUERTE){ p.cr=30;p.cg=20;p.cb=40;e->o+=.05f; }
        else if(r.dominio==DOMINIO_CUERPO){ p.cr=210;p.cg=170;p.cb=140;p.x=rf(e,90,166);p.y=rf(e,60,220); }
        else if(r.dominio==DOMINIO_EMOCION){ p.cr=220;p.cg=80;p.cb=130;p.vx=rf(e,-.5f,.5f);p.vy=rf(e,-.5f,.5f); }
        else if(r.dominio==DOMINIO_MOVIMIENTO){ p.cr=255;p.cg=210;p.cb=80;p.vx=rf(e,-4,4);p.vy=rf(e,-2,2); }
        else if(r.dominio==DOMINIO_TIEMPO){ p.cr=200;p.cg=200;p.cb=220;p.r=1;p.vx=.2f;p.vy=0; }
        else if(r.dominio==DOMINIO_SONIDO){ p.cr=150;p.cg=210;p.cb=255;p.r=8.0f+i;p.vx=0;p.vy=0; }
        else if(r.dominio==DOMINIO_FORMA){ p.cr=230;p.cg=230;p.cb=230;p.vx=0;p.vy=0; }
        else if(r.dominio==DOMINIO_VIDA){ p.cr=90;p.cg=210;p.cb=100;p.y=rf(e,100,240);p.vy=rf(e,-1.2f,-.1f); }
        else { p.cr=(unsigned char)(120+(h%100)); p.cg=(unsigned char)(120+((h/7)%100)); p.cb=(unsigned char)(140+((h/13)%100)); }
        if(r.clase==CLASE_VERBO){ p.vx*=2.5f; p.vy*=2.5f; p.vida+=20; }
        if(r.clase==CLASE_ADJETIVO){ p.r+=2; }
        if(e->n<4096) e->p[e->n++]=p;
    }
    if(r.clase==CLASE_VERBO && r.dominio==DOMINIO_MOVIMIENTO) e->v+=.2f;
    if(r.clase==CLASE_VERBO && r.dominio==DOMINIO_MUERTE) e->g+=.05f;
    (void)idx;
}

static void paso(E *e){ int i; for(i=0;i<e->n;i++){ P *p=&e->p[i]; if(p->vida<=0) continue; p->vy+=e->g; p->vx+=e->v*.01f; if(p->d==DOMINIO_FUEGO) p->vy-=.12f; if(p->d==DOMINIO_AGUA){ if(p->y>200) p->vy-=.05f; p->vx*=.99f; } if(p->d==DOMINIO_AIRE) p->vx+=.05f; p->x+=p->vx; p->y+=p->vy; if(p->x<0)p->x+=256; if(p->x>255)p->x-=256; if(p->y<0)p->y+=256; if(p->y>255)p->y-=256; p->vida-=1; } }

static void dib(E *e){ int i; for(i=0;i<e->n;i++){ P *p=&e->p[i]; int a,ra,j; if(p->vida<=0) continue; a=(int)(10+p->vida*.15f); if(a>35)a=35; ra=(int)(p->r*e->z); if(ra<1)ra=1; if(p->d==DOMINIO_SONIDO){ for(j=0;j<24;j++){ float ang=j*.2618f, rr=(p->r+(40-p->vida)*.3f); pon(e,(int)(p->x+cosf(ang)*rr),(int)(p->y+sinf(ang)*rr),p->cr,p->cg,p->cb,a); } } else if(p->d==DOMINIO_FORMA){ int k=(int)p->r; for(j=-k;j<=k;j++){ pon(e,(int)p->x+j,(int)p->y-k,p->cr,p->cg,p->cb,a); pon(e,(int)p->x+j,(int)p->y+k,p->cr,p->cg,p->cb,a); pon(e,(int)p->x-k,(int)p->y+j,p->cr,p->cg,p->cb,a); pon(e,(int)p->x+k,(int)p->y+j,p->cr,p->cg,p->cb,a); } } else cir(e,(int)p->x,(int)p->y,(int)p->r,p->cr,p->cg,p->cb,a); } }

static void ambiente(E *e){ int y,x; for(y=0;y<256;y++) for(x=0;x<256;x++){ int r=e->px[y][x][0]+(int)(e->l*20)-(int)(e->o*18), g=e->px[y][x][1]+(int)(e->l*18)-(int)(e->o*18), b=e->px[y][x][2]+(int)(e->l*10)-(int)(e->o*15); e->px[y][x][0]=(unsigned char)(r<0?0:r>255?255:r); e->px[y][x][1]=(unsigned char)(g<0?0:g>255?255:g); e->px[y][x][2]=(unsigned char)(b<0?0:b>255?255:b); } }

static void copiar_palabra(const char *s,size_t n,char *out){ size_t i,j=0; for(i=0;i<n&&j+1<128;i++){ unsigned char c=(unsigned char)s[i]; if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||c>=128){ if(c>='A'&&c<='Z') c=(unsigned char)(c-'A'+'a'); out[j++]=(char)c; } } out[j]=0; }

static void guardar(E *e,const char *ruta){ FILE *f=fopen(ruta,"wb"); int y,x; if(!f) return; fprintf(f,"P6\n256 256\n255\n"); for(y=0;y<256;y++) for(x=0;x<256;x++){ fputc(e->px[y][x][0],f); fputc(e->px[y][x][1],f); fputc(e->px[y][x][2],f); } fclose(f); }

static void cam(E*e){ if(e->z<0.6f)e->z=0.6f; if(e->z>2.2f)e->z=2.2f; e->cx+=e->v*0.4f; e->cy+=e->g*8.0f; if(e->cx<-60)e->cx=-60; if(e->cx>316)e->cx=316; if(e->cy<-60)e->cy=-60; if(e->cy>316)e->cy=316; }
static void pausa(E*e,int n){ int i; for(i=0;i<n;i++){ cam(e); paso(e); if((i&1)==0) dib(e); } }
static void marco(E*e,const char*salida,int k,int total){ char ruta[512]; FILE*f; int y,x; const char *ext=strstr(salida,".ppm"); int base=ext?(int)(ext-salida):(int)strlen(salida); if(k<0||k>=total) return; snprintf(ruta,sizeof(ruta),"%.*s_%02d.ppm",base,salida,k); f=fopen(ruta,"wb"); if(!f) return; fprintf(f,"P6\n256 256\n255\n"); for(y=0;y<256;y++) for(x=0;x<256;x++){ fputc(e->px[y][x][0],f); fputc(e->px[y][x][1],f); fputc(e->px[y][x][2],f);} fclose(f); }

int obra_generar_desde_texto(const char *texto,const char *salida){
    E e; const char *p=texto; int total=0,verso=0; memset(&e,0,sizeof(e)); e.s=2166136261u; e.cx=128; e.cy=128; e.z=1.0f;
    for(int y=0;y<256;y++) for(int x=0;x<256;x++){ e.px[y][x][0]=8; e.px[y][x][1]=10; e.px[y][x][2]=18; }
    while(*p){
        unsigned char c=(unsigned char)*p;
        if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||c>=128){
            const char *ini=p; char w[128]; while(*p && (((unsigned char)*p>='A'&&(unsigned char)*p<='Z')||((unsigned char)*p>='a'&&(unsigned char)*p<='z')||((unsigned char)*p)>=128)) p++; copiar_palabra(ini,(size_t)(p-ini),w);
            if(w[0]){ rasgos_poeticos r=clasificar_palabra(w); e.s^=(uint32_t)(unsigned char)w[0]*((uint32_t)verso+1); e.s*=16777619u; pal(&e,w,total); if(r.clase==CLASE_VERBO) e.z+=0.01f; if(r.dominio==DOMINIO_TIEMPO) e.z-=0.02f; if(r.dominio==DOMINIO_MOVIMIENTO) e.cx+=3.0f; total++; pausa(&e,2+(total%3)); }
            continue;
        }
        if(c=='\n'){ verso++; e.cy+=12.0f; e.z+=0.02f; pausa(&e,8); if((verso%2)==0) marco(&e,salida,verso/2,99); }
        else if(c=='.' || c==';' || c==':'){ pausa(&e,10); e.v*=0.8f; e.z-=0.01f; }
        else if(c==','){ pausa(&e,4); e.cx+=2.0f; }
        else if(c=='!' ){ pausa(&e,6); e.v+=0.3f; e.l+=0.05f; e.z+=0.05f; }
        else if(c=='?' ){ pausa(&e,6); e.v*=-0.5f; e.cy-=6.0f; }
        p++;
    }
    pausa(&e,24); ambiente(&e); guardar(&e,salida); return total;
}
