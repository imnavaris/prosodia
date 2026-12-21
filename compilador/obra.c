#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include "texto.h"

typedef enum { DOMINIO_NINGUNO=0,DOMINIO_AGUA,DOMINIO_FUEGO,DOMINIO_AIRE,DOMINIO_TIERRA,DOMINIO_LUZ,DOMINIO_SOMBRA,DOMINIO_CUERPO,DOMINIO_EMOCION,DOMINIO_MOVIMIENTO,DOMINIO_TIEMPO,DOMINIO_SONIDO,DOMINIO_FORMA,DOMINIO_VIDA,DOMINIO_MUERTE } dominio_poetico;
typedef enum { CLASE_NINGUNA=0,CLASE_SUSTANTIVO,CLASE_VERBO,CLASE_ADJETIVO,CLASE_ADVERBIO,CLASE_OTRO } clase_palabra;
typedef enum { NUMERO_INDEFINIDO=0,NUMERO_SINGULAR,NUMERO_PLURAL } numero_palabra;
typedef struct { dominio_poetico dominio; clase_palabra clase; numero_palabra numero; int intensidad; } rasgos_poeticos;
rasgos_poeticos clasificar_palabra(const char *palabra);

typedef struct { float x,y,vx,vy,r,vida; unsigned char cr,cg,cb,forma; dominio_poetico d; } P;
typedef struct { float energia,calma,caos,niebla,tinta; unsigned char modo; } Estilo;
typedef struct { rasgos_poeticos r; char w[64]; unsigned char pausa; } Op;
typedef struct { P *p; Op *ops; unsigned char *px; int n,opn,opcap,pcap,dom[16],top1,top2,tick,an,al; float g,v,l,o,cx,cy,z,ox,oy; uint32_t s,base; Estilo es; } E;

static uint32_t h32(uint32_t x){ x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; x^=x>>16; return x; }
static uint32_t R(E *e){ uint32_t x=e->s?e->s:1; x^=x<<13; x^=x>>17; x^=x<<5; return e->s=x; }
static float rf(E *e,float a,float b){ return a+((float)(R(e)%10000)/10000.0f)*(b-a); }
static float cl(float v,float a,float b){ return v<a?a:(v>b?b:v); }
static int eq(const char*a,const char*b){ return strcmp(a,b)==0; }
static int dentro(E *e,int x,int y){ return (unsigned)x<(unsigned)e->an && (unsigned)y<(unsigned)e->al; }
static void pxpon(E *e,int x,int y,int r,int g,int b,int a){ unsigned char *q; if(!dentro(e,x,y)||a<=0) return; if(a>100) a=100; q=e->px+(y*e->an+x)*3; q[0]=(unsigned char)((q[0]*(100-a)+r*a)/100); q[1]=(unsigned char)((q[1]*(100-a)+g*a)/100); q[2]=(unsigned char)((q[2]*(100-a)+b*a)/100); }
static void pon(E *e,int x,int y,int r,int g,int b,int a){ int jx=((int)(h32((uint32_t)(x*73856093u)^(uint32_t)(y*19349663u)^e->s)&3u)-1); int jy=((int)(h32((uint32_t)(x*19349663u)^(uint32_t)(y*83492791u)^e->s^1u)&3u)-1); float caos=e->es.caos*2.0f; int sx=(int)((x-e->cx)*e->z+e->an/2 + e->ox)+jx+(int)(caos*((int)(h32((uint32_t)x*13u^ (uint32_t)y*7u^e->s)&7u)-3)); int sy=(int)((y-e->cy)*e->z+e->al/2 + e->oy)+jy; if(a>4 && (h32((uint32_t)(x*13+y*7)^e->s)&7u)==0) a-=2; pxpon(e,sx,sy,r,g,b,a); }
static void lin(E *e,int x0,int y0,int x1,int y1,int r,int g,int b,int a){ int dx=abs(x1-x0),sx=x0<x1?1:-1,dy=-abs(y1-y0),sy=y0<y1?1:-1,err=dx+dy; for(;;){ pon(e,x0,y0,r,g,b,a); if(x0==x1&&y0==y1) break; { int e2=2*err; if(e2>=dy){err+=dy;x0+=sx;} if(e2<=dx){err+=dx;y0+=sy;} } } }
static void mancha(E *e,int cx,int cy,int rx,int ry,int r,int g,int b,int a){ int y,x,rrx=rx<1?1:rx,rry=ry<1?1:ry; for(y=cy-rry-3;y<=cy+rry+3;y++) for(x=cx-rrx-3;x<=cx+rrx+3;x++){ float dx=(float)(x-cx)/(float)rrx, dy=(float)(y-cy)/(float)rry; float n=1.0f+((int)(h32((uint32_t)((x+cx)*11+(y+cy)*17)^e->s)&15u)-8)*0.03f; float d2=(dx*dx+dy*dy)*n; if(d2<1.3f){ float t=1.0f-d2/1.3f; int aa=(int)(a*t*(0.75f+((h32((uint32_t)(x*5+y*3)^e->s)&15u)/100.0f))); if(e->es.modo==1) aa=(int)(aa*0.55f); if(e->es.modo==4) aa=(int)(aa*0.80f); if(aa>100) aa=100; if(aa>0) pon(e,x,y,r,g,b,aa); } } }
static void anillo(E *e,int cx,int cy,int ra,int gr,int r,int g,int b,int a){ int y,x,rr=ra<2?2:ra; for(y=cy-rr-2;y<=cy+rr+2;y++) for(x=cx-rr-2;x<=cx+rr+2;x++){ float d=sqrtf((float)((x-cx)*(x-cx)+(y-cy)*(y-cy))); float t=fabsf(d-(float)rr); if(t<=(float)gr){ int aa=(int)(a*(1.0f-t/(float)(gr<1?1:gr))); if(aa>0) pon(e,x,y,r,g,b,aa); } } }
static void bloque(E *e,int x0,int y0,int x1,int y1,int r,int g,int b,int a){ int x,y,t; if(x0>x1){t=x0;x0=x1;x1=t;} if(y0>y1){t=y0;y0=y1;y1=t;} for(y=y0;y<=y1;y++) for(x=x0;x<=x1;x++){ int aa=a-((int)(h32((uint32_t)(x*9+y*11)^e->s)&7u)); if(aa>0) pon(e,x,y,r,g,b,aa); } }
static void trazo(E *e,int x0,int y0,int x1,int y1,int r,int g,int b,int a,int gr){ int i; for(i=-gr;i<=gr;i++){ lin(e,x0+i,y0,x1+i,y1,r,g,b,a); if(gr>1) lin(e,x0,y0+i,x1,y1+i,r,g,b,a>2?a-2:a); } }
static void grano(E *e,int cx,int cy,int ra,int r,int g,int b,int a,int n){ int i; for(i=0;i<n;i++){ int x=cx+((int)(R(e)%(unsigned)(ra*2+1))-ra); int y=cy+((int)(R(e)%(unsigned)(ra*2+1))-ra); pon(e,x,y,r,g,b,a); } }

static void paleta_dom(E *e,int dom,int idx,int *r,int *g,int *b){
    int v=(int)((e->base>>((idx%7)*3))&0x3f);
    switch(dom){
        case DOMINIO_AGUA: *r=35+v/3; *g=120+v/2; *b=190+v/4; break;
        case DOMINIO_FUEGO: *r=225+v/4; *g=95+v; *b=30+v/3; break;
        case DOMINIO_AIRE: *r=175+v/2; *g=210+v/3; *b=235+v/5; break;
        case DOMINIO_TIERRA: *r=110+v/2; *g=95+v/3; *b=55+v/4; break;
        case DOMINIO_LUZ: *r=245; *g=235-v/4; *b=170+v/2; break;
        case DOMINIO_SOMBRA: *r=28+v/4; *g=24+v/4; *b=52+v/2; break;
        case DOMINIO_CUERPO: *r=215+v/4; *g=165+v/3; *b=135+v/3; break;
        case DOMINIO_EMOCION: *r=205+v/4; *g=80+v; *b=125+v/2; break;
        case DOMINIO_MOVIMIENTO: *r=245; *g=200+v/3; *b=80+v/2; break;
        case DOMINIO_TIEMPO: *r=145+v/2; *g=150+v/2; *b=185+v/2; break;
        case DOMINIO_SONIDO: *r=130+v/2; *g=190+v/3; *b=215+v/4; break;
        case DOMINIO_FORMA: *r=185+v/2; *g=185+v/3; *b=195+v/3; break;
        case DOMINIO_VIDA: *r=75+v/3; *g=175+v/2; *b=90+v/3; break;
        case DOMINIO_MUERTE: *r=40+v/4; *g=32+v/4; *b=48+v/3; break;
        default: *r=140+v; *g=130+((v*3)%60); *b=155+((v*2)%50); break;
    }
}

static void fondo(E *e){
    int x,y,r1,g1,b1,r2,g2,b2;
    paleta_dom(e,e->top1,0,&r1,&g1,&b1);
    paleta_dom(e,e->top2,1,&r2,&g2,&b2);
    for(y=0;y<e->al;y++) for(x=0;x<e->an;x++){
        float nx=(float)x/(float)(e->an<1?1:e->an), ny=(float)y/(float)(e->al<1?1:e->al);
        float m=0.5f+0.5f*sinf(nx*3.14159f + (float)e->base*0.00001f);
        float n=0.5f+0.5f*cosf(ny*2.4f + nx*1.2f);
        int r=(int)(r1*(1.0f-m)*0.45f + r2*m*0.35f + 18*n);
        int g=(int)(g1*(1.0f-m)*0.45f + g2*m*0.35f + 18*n);
        int b=(int)(b1*(1.0f-m)*0.45f + b2*m*0.35f + 22*n);
        pxpon(e,x,y,(int)cl((float)r,0,255),(int)cl((float)g,0,255),(int)cl((float)b,0,255),100);
    }
}

static void aplicar_estilo(E *e,const char*w){
    if(eq(w,"acuarela")){ e->es.modo=1; e->es.niebla=cl(e->es.niebla+.08f,0,1); }
    if(eq(w,"óleo")||eq(w,"oleo")){ e->es.modo=4; e->es.tinta=cl(e->es.tinta+.2f,0,1); }
    if(eq(w,"tinta")){ e->es.modo=2; e->es.tinta=cl(e->es.tinta+.3f,0,1); }
    if(eq(w,"neón")||eq(w,"neon")){ e->es.modo=3; e->es.energia=cl(e->es.energia+.3f,0,2); }
    if(eq(w,"bruma")||eq(w,"niebla")){ e->es.niebla=cl(e->es.niebla+.25f,0,1); }
    if(eq(w,"oscuro")||eq(w,"oscuridad")||eq(w,"sombras")) e->o+=.12f;
    if(eq(w,"brillante")||eq(w,"luz")) e->l+=.12f;
    if(eq(w,"caos")) e->es.caos=cl(e->es.caos+.25f,0,1);
    if(eq(w,"calma")||eq(w,"quieto")||eq(w,"quieta")) e->es.calma=cl(e->es.calma+.25f,0,1);
    if(eq(w,"rápido")||eq(w,"rapido")||eq(w,"veloz")) e->es.energia=cl(e->es.energia+.25f,0,2);
    if(eq(w,"lento")||eq(w,"lenta")) e->es.calma=cl(e->es.calma+.15f,0,1);
}

static int es_oscura(const char*w){ return eq(w,"miedo")||eq(w,"temor")||eq(w,"pavor")||eq(w,"oscuridad")||eq(w,"oscuro")||eq(w,"sombra")||eq(w,"sombras")||eq(w,"noche")||eq(w,"muerte")||eq(w,"vacío")||eq(w,"vacio"); }
static int es_mov(const char*w){ return eq(w,"baila")||eq(w,"bailar")||eq(w,"danza")||eq(w,"correr")||eq(w,"corre")||eq(w,"vuela")||eq(w,"volar")||eq(w,"gira")||eq(w,"mover")||eq(w,"movimiento")||eq(w,"propaga")||eq(w,"cae")||eq(w,"salta")||eq(w,"tiembla")||eq(w,"temblar"); }

typedef struct { float valencia,energia,temperatura,rugosidad,ritmo,simetria,densidad; } Rasgo;
static Rasgo rasgos(const char*w,rasgos_poeticos r){
    Rasgo g; uint32_t h=2166136261u; int n=0,vocal=0,aguda=0,suave=0;
    memset(&g,0,sizeof(g));
    for(const unsigned char*p=(const unsigned char*)w; *p; p++){ h^=*p; h*=16777619u; n++; if(*p=='a'||*p=='e'||*p=='i'||*p=='o'||*p=='u') vocal++; if(*p=='r'||*p=='k'||*p=='t'||*p=='p'||*p=='g'||*p=='d') aguda++; if(*p=='s'||*p=='l'||*p=='m'||*p=='n'||*p=='f') suave++; }
    g.valencia = (r.dominio==DOMINIO_LUZ||r.dominio==DOMINIO_VIDA)?0.8f: (r.dominio==DOMINIO_SOMBRA||r.dominio==DOMINIO_MUERTE)?-0.8f: ((float)((h>>4)&255)-128.0f)/128.0f;
    g.energia = (r.clase==CLASE_VERBO?0.7f:0.35f) + r.intensidad*0.15f + (r.dominio==DOMINIO_MOVIMIENTO||r.dominio==DOMINIO_FUEGO?0.35f:0);
    g.temperatura = (r.dominio==DOMINIO_FUEGO||r.dominio==DOMINIO_LUZ)?0.9f: (r.dominio==DOMINIO_AGUA||r.dominio==DOMINIO_SOMBRA)?-0.7f: ((float)((h>>12)&255)-128.0f)/160.0f;
    g.rugosidad = n? (float)aguda/(float)n : 0.2f; g.rugosidad += r.dominio==DOMINIO_TIERRA?0.25f:0;
    g.ritmo = n? (float)vocal/(float)n : 0.4f; g.ritmo += r.clase==CLASE_VERBO?0.1f:0;
    g.simetria = n? (float)suave/(float)n : 0.3f;
    g.densidad = 0.25f + r.intensidad*0.2f + (r.numero==NUMERO_PLURAL?0.2f:0);
    if(g.energia>1.5f) g.energia=1.5f;
    if(g.rugosidad>1) g.rugosidad=1;
    if(g.ritmo>1) g.ritmo=1;
    if(g.simetria>1) g.simetria=1;
    if(g.densidad>1.2f) g.densidad=1.2f;
    return g;
}

static void mutar_estado(E *e,rasgos_poeticos r,const char*w){
    Rasgo g=rasgos(w,r);
    if(r.dominio==DOMINIO_LUZ) e->l+=.03f+g.valencia*0.01f;
    if(r.dominio==DOMINIO_SOMBRA||r.dominio==DOMINIO_MUERTE) e->o+=.04f-g.valencia*0.01f;
    if(r.dominio==DOMINIO_FUEGO){ e->l+=.015f+g.temperatura*0.01f; e->es.caos+=.005f+g.rugosidad*0.01f; }
    if(r.dominio==DOMINIO_AGUA) e->es.niebla=cl(e->es.niebla+.01f+g.simetria*0.01f,0,1);
    if(r.dominio==DOMINIO_AIRE) e->v+=.15f+g.energia*0.1f;
    if(r.dominio==DOMINIO_MOVIMIENTO) e->es.energia=cl(e->es.energia+.08f+g.energia*0.08f,0,2);
    if(r.dominio==DOMINIO_EMOCION) e->es.caos=cl(e->es.caos+.01f+g.rugosidad*0.02f,0,1);
    if(r.clase==CLASE_VERBO) e->es.energia=cl(e->es.energia+.04f,0,2);
    if(r.numero==NUMERO_PLURAL) e->z*=0.997f;
    if(es_oscura(w)){ e->o+=.035f; e->es.niebla=cl(e->es.niebla+.02f,0,1); }
    if(es_mov(w)) e->es.energia=cl(e->es.energia+.10f+g.energia*0.05f,0,2);
    if(eq(w,"azar")||eq(w,"azaroso")) e->es.caos=cl(e->es.caos+.18f,0,1);
    if(eq(w,"propaga")||eq(w,"propagar")) e->es.energia=cl(e->es.energia+.08f,0,2);
}

static void escena(E *e,rasgos_poeticos r,const char*w,int idx){
    Rasgo g=rasgos(w,r);
    int i,c=1+r.intensidad+(r.numero==NUMERO_PLURAL?2:0)+(int)(g.densidad*2.0f);
    uint32_t h=h32((uint32_t)idx*2654435761u ^ e->base ^ (uint32_t)r.dominio*97u);
    float fase=(float)e->tick*(0.04f+g.ritmo*0.08f) + (float)idx*0.3f;
    for(i=0;i<c;i++){
        int pr,pg,pb; float x,y,vx,vy,rad,rad2; int forma;
        paleta_dom(e,r.dominio,idx,&pr,&pg,&pb);
        x=rf(e,40,(float)e->an-40); y=rf(e,40,(float)e->al-40);
        vx=rf(e,-1.2f,1.2f)*(0.6f+g.energia+e->es.energia-e->es.calma*0.5f); vy=rf(e,-1.0f,1.0f)*(0.6f+g.energia+e->es.energia-e->es.calma*0.5f);
        rad=(8+rf(e,0,28)+r.intensidad*6)*(0.7f+g.densidad*0.6f); rad2=rad*(0.25f+g.rugosidad*0.8f+((h>>(i&7))&7u)*0.04f);
        forma=(int)((h>>((i*3)&15))%5u);
        if(g.temperatura>0.3f){ pr=(int)cl(pr+g.temperatura*35,0,255); pb=(int)cl(pb-g.temperatura*20,0,255); }
        if(g.temperatura<-0.3f){ pb=(int)cl(pb-g.temperatura*35,0,255); pr=(int)cl(pr+g.temperatura*20,0,255); }
        if(es_oscura(w)){ pr=(pr*30)/100; pg=(pg*30)/100; pb=(pb*45+40)/100; }
        if(r.dominio==DOMINIO_AGUA){ y=rf(e,e->al*0.35f,(float)e->al-30); vx=rf(e,-2.2f,2.2f); vy=rf(e,-.2f,.2f); forma=2; }
        else if(r.dominio==DOMINIO_FUEGO){ y=rf(e,e->al*0.25f,(float)e->al-40); vy=rf(e,-2.5f,-.3f)-e->es.energia*.3f; forma=4; }
        else if(r.dominio==DOMINIO_AIRE){ y=rf(e,20,e->al*0.7f); vx=rf(e,.4f,2.2f); vy=rf(e,-.2f,.2f); forma=2; }
        else if(r.dominio==DOMINIO_TIERRA){ y=rf(e,e->al*0.45f,(float)e->al-20); vx*=.2f; vy*=.2f; forma=0; }
        else if(r.dominio==DOMINIO_LUZ){ y=rf(e,20,e->al*0.65f); forma=1; }
        else if(r.dominio==DOMINIO_SOMBRA||r.dominio==DOMINIO_MUERTE){ y=rf(e,e->al*0.25f,(float)e->al-20); forma=0; }
        else if(r.dominio==DOMINIO_MOVIMIENTO){ forma=2; vx=rf(e,-3.5f,3.5f); vy=rf(e,-2.0f,2.0f); }
        else if(r.dominio==DOMINIO_FORMA){ forma=r.clase==CLASE_VERBO?2:(r.clase==CLASE_ADJETIVO?1:3); }
        if(eq(w,"propaga")||eq(w,"propagar")){ rad*=1.5f; forma=4; }
        if(eq(w,"invita")||eq(w,"invitar")){ x=e->an*0.5f+rf(e,-120,120); y=e->al*0.5f+rf(e,-80,80); forma=1; }
        if(eq(w,"azar")||eq(w,"azaroso")||eq(w,"caos")){ vx*=2.2f; vy*=2.2f; forma=4; }
        if(eq(w,"existe")||eq(w,"existir")){ x=e->an*0.5f+rf(e,-60,60); y=e->al*0.5f+rf(e,-60,60); forma=0; rad*=1.2f; }
        if(es_mov(w)) forma=2;
        /* campo de interferencia */
        { float onda=sinf(fase+i*0.7f + x*0.01f*g.ritmo) + cosf(fase*0.8f+i*0.5f + y*0.01f*g.ritmo);
          x+=onda*18.0f*(0.3f+g.energia);
          y+=cosf(fase*0.6f+i*0.9f + x*0.008f)*12.0f*(0.3f+g.energia);
          if(g.simetria>0.55f){ float mx=e->an-x; mancha(e,(int)mx,(int)y,(int)(rad*0.7f),(int)(rad2*0.7f),pr,pg,pb,6+r.intensidad); }
        }
        if(forma==0){ mancha(e,(int)x,(int)y,(int)rad,(int)rad2,pr,pg,pb,10+r.intensidad*2); grano(e,(int)x,(int)y,(int)rad,pr,pg,pb,6,8+(int)(g.densidad*18)); }
        else if(forma==1){ anillo(e,(int)x,(int)y,(int)rad,(int)(2+rad*0.15f),pr,pg,pb,14); mancha(e,(int)x,(int)y,(int)(rad*0.35f),(int)(rad*0.35f),pr,pg,pb,6); }
        else if(forma==2){ int len=(int)(rad*(2.0f+g.energia*2.0f)+e->es.energia*18); trazo(e,(int)(x-vx*len*0.2f),(int)(y-vy*len*0.2f),(int)(x+vx*len*0.2f),(int)(y+vy*len*0.2f),pr,pg,pb,10+r.intensidad*2,(int)(1+rad*0.08f+g.rugosidad*2)); }
        else if(forma==3){ bloque(e,(int)(x-rad),(int)(y-rad2),(int)(x+rad),(int)(y+rad2),pr,pg,pb,8+r.intensidad*2); }
        else { grano(e,(int)x,(int)y,(int)(rad*2.2f),pr,pg,pb,10,20+(int)(g.densidad*25)); mancha(e,(int)x,(int)y,(int)(rad*0.8f),(int)(rad*1.3f),pr,pg,pb,7); }
        if(e->n<e->pcap){ P p; memset(&p,0,sizeof(p)); p.x=x; p.y=y; p.vx=vx; p.vy=vy; p.r=rad*0.4f; p.vida=120+rf(e,0,140)*(0.7f+g.ritmo); p.cr=(unsigned char)cl((float)pr,0,255); p.cg=(unsigned char)cl((float)pg,0,255); p.cb=(unsigned char)cl((float)pb,0,255); p.d=r.dominio; p.forma=(unsigned char)forma; e->p[e->n++]=p; }
    }
}

static void paso(E *e){ int i; float efr=e->es.energia-e->es.calma*0.5f; if(efr<0) efr=0; for(i=0;i<e->n;i++){ P *p=&e->p[i]; if(p->vida<=0) continue; p->vy+=e->g*0.02f; p->vx+=e->v*0.003f; if(p->d==DOMINIO_FUEGO) p->vy-=0.05f*(1.0f+efr); if(p->d==DOMINIO_AGUA){ if(p->y>e->al*0.55f) p->vy-=0.02f; p->vx*=0.995f; } if(p->d==DOMINIO_AIRE) p->vx+=0.02f*(1.0f+efr); if(p->d==DOMINIO_MOVIMIENTO){ p->vx*=1.01f; p->vy*=1.01f; } p->x+=p->vx*(0.7f+efr*0.5f); p->y+=p->vy*(0.7f+efr*0.5f); if(p->x<-20)p->x+=e->an+40; if(p->x>e->an+20)p->x-=e->an+40; if(p->y<-20)p->y+=e->al+40; if(p->y>e->al+20)p->y-=e->al+40; p->vida-=1; } }

static void dib(E *e){ int i; for(i=0;i<e->n;i++){ P *p=&e->p[i]; int a,ra; if(p->vida<=0) continue; a=(int)(6+p->vida*0.10f+e->es.energia*6); if(a>55) a=55; ra=(int)(p->r*(0.8f+e->z*0.2f)); if(ra<1) ra=1; if(e->es.modo==2) trazo(e,(int)(p->x-p->vx*4),(int)(p->y-p->vy*4),(int)p->x,(int)p->y,p->cr/4,p->cg/4,p->cb/4,a,1);
        else if(e->es.modo==3){ anillo(e,(int)p->x,(int)p->y,ra+2,2,p->cr,p->cg,p->cb,a/2+2); pxpon(e,(int)((p->x-e->cx)*e->z+e->an/2+e->ox),(int)((p->y-e->cy)*e->z+e->al/2+e->oy),255,255,255,a/2); }
        else if(e->es.modo==1) mancha(e,(int)p->x,(int)p->y,ra+4,ra+3,p->cr,p->cg,p->cb,a/2);
        else if(e->es.modo==4) mancha(e,(int)p->x,(int)p->y,ra+2,ra+2,p->cr,p->cg,p->cb,a/2+6);
        else { if(p->forma==2) trazo(e,(int)(p->x-p->vx*3),(int)(p->y-p->vy*3),(int)p->x,(int)p->y,p->cr,p->cg,p->cb,a/2,1);
               else if(p->forma==3) bloque(e,(int)(p->x-ra),(int)(p->y-ra/2),(int)(p->x+ra),(int)(p->y+ra/2),p->cr,p->cg,p->cb,a/3);
               else mancha(e,(int)p->x,(int)p->y,ra,ra/2+1,p->cr,p->cg,p->cb,a/3); } } }

static void post(E *e){ int x,y; if(e->es.modo==1||e->es.modo==4||e->es.niebla>0.2f){ int reps=(e->es.modo==1||e->es.modo==4)?1:0; for(int k=0;k<=reps;k++) for(y=1;y<e->al-1;y++) for(x=1;x<e->an-1;x++){ int c; for(c=0;c<3;c++){ unsigned char *q=e->px+(y*e->an+x)*3; int v=(q[c]*58 + q[c-3]*10 + q[c+3]*10 + q[c-e->an*3]*11 + q[c+e->an*3]*11)/100; q[c]=(unsigned char)v; } } }
    for(y=0;y<e->al;y++) for(x=0;x<e->an;x++){ unsigned char *q=e->px+(y*e->an+x)*3; int r=q[0]+(int)(e->l*18)-(int)(e->o*26), g=q[1]+(int)(e->l*14)-(int)(e->o*22), b=q[2]+(int)(e->l*10)-(int)(e->o*18); float dx=(x-e->an/2)/(float)(e->an/2), dy=(y-e->al/2)/(float)(e->al/2), v=1.0f-(dx*dx+dy*dy)*(0.18f+e->es.caos*0.08f); r=(int)(r*v); g=(int)(g*v); b=(int)(b*v); if(e->es.niebla>0){ float n=e->es.niebla*0.35f; r=(int)(r*(1-n)+200*n); g=(int)(g*(1-n)+210*n); b=(int)(b*(1-n)+225*n);} { int n=((int)(h32((uint32_t)x*73856093u^(uint32_t)y*19349663u^e->s)&7u)-3); r+=n; g+=n; b+=n; } q[0]=(unsigned char)cl((float)r,0,255); q[1]=(unsigned char)cl((float)g,0,255); q[2]=(unsigned char)cl((float)b,0,255);} }

static void u32be(unsigned char *b,uint32_t v){ b[0]=(unsigned char)(v>>24); b[1]=(unsigned char)(v>>16); b[2]=(unsigned char)(v>>8); b[3]=(unsigned char)v; }
static void adler32(const unsigned char *d,size_t n,uint32_t *a1,uint32_t *a2){ size_t i; for(i=0;i<n;i++){ *a1=(*a1+d[i])%65521u; *a2=(*a2+*a1)%65521u; } }
static int png_chunk(FILE *f,const char *tipo,const unsigned char *data,size_t n){ unsigned char len[4],crc[4]; uint32_t c=0xffffffffu; size_t i; u32be(len,(uint32_t)n); if(fwrite(len,1,4,f)!=4) return -1; if(fwrite(tipo,1,4,f)!=4) return -1; if(n && fwrite(data,1,n,f)!=n) return -1; for(i=0;i<4;i++){ uint32_t k=(c^(unsigned char)tipo[i])&0xffu; int j; for(j=0;j<8;j++) k=(k&1u)?(0xedb88320u^(k>>1)):(k>>1); c=(c>>8)^k; } for(i=0;i<n;i++){ uint32_t k=(c^data[i])&0xffu; int j; for(j=0;j<8;j++) k=(k&1u)?(0xedb88320u^(k>>1)):(k>>1); c=(c>>8)^k; } u32be(crc,c^0xffffffffu); if(fwrite(crc,1,4,f)!=4) return -1; return 0; }

static int guardar_png(E *e,const char *ruta){
    FILE *f=fopen(ruta,"wb"); static const unsigned char sig[8]={137,80,78,71,13,10,26,10};
    unsigned char ihdr[13]; size_t rawn=(size_t)e->al*((size_t)e->an*3+1); unsigned char *raw,*z; size_t zcap,zn=0,off=0; uint32_t a1=1,a2=0; int y;
    if(!f) return -1;
    if(fwrite(sig,1,8,f)!=8){ fclose(f); return -1; }
    u32be(ihdr,(uint32_t)e->an); u32be(ihdr+4,(uint32_t)e->al); ihdr[8]=8; ihdr[9]=2; ihdr[10]=0; ihdr[11]=0; ihdr[12]=0;
    if(png_chunk(f,"IHDR",ihdr,13)!=0){ fclose(f); return -1; }
    raw=(unsigned char*)malloc(rawn); if(!raw){ fclose(f); return -1; }
    for(y=0;y<e->al;y++){ raw[(size_t)y*((size_t)e->an*3+1)]=0; memcpy(raw+(size_t)y*((size_t)e->an*3+1)+1,e->px+(size_t)y*(size_t)e->an*3,(size_t)e->an*3); }
    adler32(raw,rawn,&a1,&a2);
    zcap=rawn + (rawn/65535+2)*5 + 6;
    z=(unsigned char*)malloc(zcap); if(!z){ free(raw); fclose(f); return -1; }
    z[zn++]=0x78; z[zn++]=0x01;
    while(off<rawn){ size_t n=rawn-off; int fin; if(n>65535) n=65535; fin=(off+n==rawn); z[zn++]=(unsigned char)fin; z[zn++]=(unsigned char)(n&0xff); z[zn++]=(unsigned char)((n>>8)&0xff); z[zn++]=(unsigned char)((~n)&0xff); z[zn++]=(unsigned char)(((~n)>>8)&0xff); memcpy(z+zn,raw+off,n); zn+=n; off+=n; }
    u32be(z+zn,(a2<<16)|a1); zn+=4;
    if(png_chunk(f,"IDAT",z,zn)!=0){ free(z); free(raw); fclose(f); return -1; }
    if(png_chunk(f,"IEND",NULL,0)!=0){ free(z); free(raw); fclose(f); return -1; }
    free(z); free(raw);
    if(fclose(f)!=0) return -1;
    return 0;
}

static int guardar(E *e,const char *ruta){
    const char *ext=strrchr(ruta,'.');
    if(ext && strcmp(ext,".png")==0) return guardar_png(e,ruta);
    FILE *f=fopen(ruta,"wb"); int y; if(!f) return -1;
    fprintf(f,"P6\n%d %d\n255\n",e->an,e->al);
    for(y=0;y<e->al;y++){ if(fwrite(e->px+(size_t)y*(size_t)e->an*3,1,(size_t)e->an*3,f)!=(size_t)e->an*3){ fclose(f); return -1; } }
    if(fclose(f)!=0) return -1;
    return 0;
}

static int agregar_op(E *e,rasgos_poeticos r,const char*w,unsigned char pausa){
    if(e->opn>=e->opcap){
        int ncap=e->opcap*2; Op *nops;
        if(ncap<2048) ncap=2048;
        nops=(Op*)realloc(e->ops,(size_t)ncap*sizeof(Op));
        if(!nops) return 0;
        e->ops=nops; e->opcap=ncap;
    }
    e->ops[e->opn].r=r;
    e->ops[e->opn].pausa=pausa;
    if(w) prosodia_copiar_palabra(w,strlen(w),e->ops[e->opn].w,sizeof(e->ops[e->opn].w));
    else e->ops[e->opn].w[0]=0;
    e->opn++;
    return 1;
}

static void parsear(E *e,const char *texto){
    const char *p=texto;
    while(*p){
        unsigned char c=(unsigned char)*p;
        if(prosodia_es_letra(c)){
            const char *ini=p; char w[128];
            while(*p && prosodia_es_letra((unsigned char)*p)) p++;
            prosodia_copiar_palabra(ini,(size_t)(p-ini),w,sizeof(w));
            if(w[0]){
                rasgos_poeticos r=clasificar_palabra(w);
                if(r.dominio==DOMINIO_NINGUNO){
                    int es_ascii=1; size_t n=strlen(w);
                    for(size_t k=0;w[k];k++){ if((unsigned char)w[k]>=128){ es_ascii=0; break; } }
                    if(es_ascii){
                        static const char *en[]={"the","and","you","your","with","that","this","from","have","are","was","were","been","not","but","what","all","can","had","her","his","one","our","out","for","she","they","them","their","there","then","when","who","will","would","into","about","just","like","more","some","than","very","over","also","after","back","only","know","time","could","make","made","want","give","even","most","much","many","well","hello","world","love","dark","light","night","dream","life","death","soul","heart","eyes","fire","water","sky","wind","rain","blood","moon","sun","star","black","white","blue","red","green","it","its","my","we","us","be","if","or","an","as","at","by","up","so","on","in","to","of","he","i","me","do","did","does","is","am","english","spanish",0};
                        int bloqueada=0;
                        for(int k=0;en[k];k++) if(strcmp(w,en[k])==0){ bloqueada=1; break; }
                        if(!bloqueada){ const char *esuf[]={"ing","tion","ness","ment","ful","less","ous","ish","ght","ould","lly",0}; for(int k=0;esuf[k];k++){ size_t m=strlen(esuf[k]); if(n>m+2 && strcmp(w+n-m,esuf[k])==0){ bloqueada=1; break; } } }
                        if(bloqueada) continue;
                        { int esp=0; const char *suf[]={"ar","er","ir","ando","iendo","yendo","ado","ada","idos","idas","amos","emos","imos","aban","aste","iste","mente","cion","sion","dad","tad","oso","osa","ables","ibles","ismo","ista","es","as","os",0};
                          static const char *comunes[]={"el","la","los","las","un","una","de","del","al","y","o","en","es","se","me","te","mi","su","sus","con","por","para","ante","sin","muy","mas","no","si","ya","que","como","pero","porque","cuando","donde","quien","cual","este","esta","esto","estos","estas","ese","esa","esos","esas","a","e","u","lo","le","les","nos","tu","yo","son","fue","ser","hay","tan","todo","toda","todos","todas","otro","otra","otros","otras","entre","sobre","desde","hacia","hasta","tambien","aqui","alli","ahora","bien","mal","nuevo","nueva","nuevos","nuevas",0};
                          for(int k=0;comunes[k];k++) if(strcmp(w,comunes[k])==0){ esp=1; break; }
                          if(!esp) for(int k=0;suf[k];k++){ size_t m=strlen(suf[k]); if(n>m+1 && strcmp(w+n-m,suf[k])==0){ esp=1; break; } }
                          if(!esp && n>2){ char c=w[n-1]; if(c=='a'||c=='o'||c=='e') esp=1; }
                          if(!esp) continue;
                        }
                    }
                }
                if(r.dominio>=0 && r.dominio<16) e->dom[(int)r.dominio]++;
                agregar_op(e,r,w,0);
            }
            continue;
        }
        if(c=='\n'){ rasgos_poeticos r; memset(&r,0,sizeof(r)); agregar_op(e,r,NULL,3); }
        else if(c=='.'||c==';'||c==':'){ rasgos_poeticos r; memset(&r,0,sizeof(r)); agregar_op(e,r,NULL,2); }
        else if(c==','){ rasgos_poeticos r; memset(&r,0,sizeof(r)); agregar_op(e,r,NULL,1); }
        p++;
    }
}

static void elegir_topes(E *e){ int i; e->top1=DOMINIO_TIEMPO; e->top2=DOMINIO_FORMA; for(i=1;i<16;i++){ if(e->dom[i]>e->dom[e->top1]){ e->top2=e->top1; e->top1=i; } else if(i!=e->top1 && e->dom[i]>e->dom[e->top2]) e->top2=i; } if(e->dom[e->top1]==0){ e->top1=DOMINIO_AIRE; e->top2=DOMINIO_LUZ; } }

static int generar(E *e,const char *texto,const char *salida,int tick,int an,int al,uint32_t semilla){
    int i; uint32_t corrida;
    memset(e,0,sizeof(*e));
    if(an<128) an=128;
    if(an>1600) an=1600;
    if(al<96) al=96;
    if(al>1200) al=1200;
    e->an=an; e->al=al; e->tick=tick; e->cx=an/2.0f; e->cy=al/2.0f; e->z=1.0f;
    e->opcap=2048; e->pcap=6000;
    e->ops=(Op*)calloc((size_t)e->opcap,sizeof(Op));
    e->p=(P*)calloc((size_t)e->pcap,sizeof(P));
    e->px=(unsigned char*)calloc((size_t)an*(size_t)al*3,1);
    if(!e->ops||!e->p||!e->px){ free(e->ops); free(e->p); free(e->px); return -1; }
    parsear(e,texto);
    e->base=2166136261u;
    for(i=0;i<e->opn;i++){ e->base^=(uint32_t)(unsigned char)e->ops[i].w[0]*((uint32_t)i+1); e->base*=16777619u; }
    if(semilla) corrida=semilla ^ (uint32_t)tick*1013u;
    else corrida = (uint32_t)tick*1013u ^ (e->base*2654435761u);
    e->s = e->base ^ (corrida & 0xffu);
    e->l += ((float)(corrida & 0x1f) - 16.0f) * 0.002f;
    e->o += ((float)((corrida >> 8) & 0x1f) - 16.0f) * 0.002f;
    e->ox = sinf((float)tick*0.05f)*8.0f;
    e->oy = cosf((float)tick*0.035f)*5.0f;
    elegir_topes(e);
    fondo(e);
    for(i=0;i<e->opn;i++){
        if(e->ops[i].pausa){ int pasos=e->ops[i].pausa==3?8:(e->ops[i].pausa==2?5:2); for(int k=0;k<pasos;k++){ paso(e); dib(e); } continue; }
        aplicar_estilo(e,e->ops[i].w);
        mutar_estado(e,e->ops[i].r,e->ops[i].w);
        escena(e,e->ops[i].r,e->ops[i].w,i);
        for(int k=0;k<3+(i%2);k++){ paso(e); dib(e); }
    }
    e->ox = sinf((float)tick*0.05f)*(8.0f+e->es.energia*10.0f);
    e->oy = cosf((float)tick*0.035f)*(5.0f+e->es.energia*8.0f);
    e->v += (float)(tick%30)*0.01f*e->es.energia;
    for(i=0;i<24+((tick*3)%36);i++){ paso(e); dib(e); }
    post(e);
    { int rc=guardar(e,salida); int n=0; for(i=0;i<e->opn;i++) if(!e->ops[i].pausa) n++; free(e->ops); free(e->p); free(e->px); return rc==0?n:-1; }
}

int obra_ir_desde_texto(const char *texto,unsigned char *buf,size_t cap){
    size_t off=4; uint32_t n=0; const char *p=texto;
    if(!texto||!buf||cap<8) return -1;
    /* first pass count */
    while(*p){ unsigned char c=(unsigned char)*p; if(prosodia_es_letra(c)){ const char*ini=p; char w[128]; while(*p && prosodia_es_letra((unsigned char)*p)) p++; prosodia_copiar_palabra(ini,(size_t)(p-ini),w,sizeof(w)); if(w[0]){ rasgos_poeticos r=clasificar_palabra(w); if(r.dominio==DOMINIO_NINGUNO){ int es_ascii=1; size_t ln=strlen(w); for(size_t k=0;w[k];k++){ if((unsigned char)w[k]>=128){ es_ascii=0; break; } } if(es_ascii){ static const char *en[]={"the","and","you","your","with","that","this","from","have","are","was","were","been","not","but","what","all","can","had","her","his","one","our","out","for","she","they","them","their","there","then","when","who","will","would","into","about","just","like","more","some","than","very","over","also","after","back","only","know","time","could","make","made","want","give","even","most","much","many","well","hello","world","love","dark","light","night","dream","life","death","soul","heart","eyes","fire","water","sky","wind","rain","blood","moon","sun","star","black","white","blue","red","green","it","its","my","we","us","be","if","or","an","as","at","by","up","so","on","in","to","of","he","i","me","do","did","does","is","am","english","spanish",0}; int bloqueada=0; for(int k=0;en[k];k++) if(strcmp(w,en[k])==0){ bloqueada=1; break; } if(!bloqueada){ const char *esuf[]={"ing","tion","ness","ment","ful","less","ous","ish","ght","ould","lly",0}; for(int k=0;esuf[k];k++){ size_t m=strlen(esuf[k]); if(ln>m+2 && strcmp(w+ln-m,esuf[k])==0){ bloqueada=1; break; } } } if(bloqueada) continue; if(!prosodia_parece_espanol(w)) continue; } }
          n++; } continue; }
        if(c=='\n'||c=='.'||c==';'||c==':'||c==',') n++;
        p++; }
    buf[0]=(unsigned char)n; buf[1]=(unsigned char)(n>>8); buf[2]=(unsigned char)(n>>16); buf[3]=(unsigned char)(n>>24);
    p=texto;
    while(*p){ unsigned char c=(unsigned char)*p; if(prosodia_es_letra(c)){ const char*ini=p; char w[128]; while(*p && prosodia_es_letra((unsigned char)*p)) p++; prosodia_copiar_palabra(ini,(size_t)(p-ini),w,sizeof(w)); if(w[0]){ rasgos_poeticos r=clasificar_palabra(w); size_t ln; if(r.dominio==DOMINIO_NINGUNO){ int es_ascii=1; size_t ln2=strlen(w); for(size_t k=0;w[k];k++){ if((unsigned char)w[k]>=128){ es_ascii=0; break; } } if(es_ascii){ static const char *en[]={"the","and","you","your","with","that","this","from","have","are","was","were","been","not","but","what","all","can","had","her","his","one","our","out","for","she","they","them","their","there","then","when","who","will","would","into","about","just","like","more","some","than","very","over","also","after","back","only","know","time","could","make","made","want","give","even","most","much","many","well","hello","world","love","dark","light","night","dream","life","death","soul","heart","eyes","fire","water","sky","wind","rain","blood","moon","sun","star","black","white","blue","red","green","it","its","my","we","us","be","if","or","an","as","at","by","up","so","on","in","to","of","he","i","me","do","did","does","is","am","english","spanish",0}; int bloqueada=0; for(int k=0;en[k];k++) if(strcmp(w,en[k])==0){ bloqueada=1; break; } if(!bloqueada){ const char *esuf[]={"ing","tion","ness","ment","ful","less","ous","ish","ght","ould","lly",0}; for(int k=0;esuf[k];k++){ size_t m=strlen(esuf[k]); if(ln2>m+2 && strcmp(w+ln2-m,esuf[k])==0){ bloqueada=1; break; } } } if(bloqueada) continue; if(!prosodia_parece_espanol(w)) continue; } }
          ln=strlen(w); if(ln>63) ln=63; if(off+8+ln>cap) return -1; buf[off++]=(unsigned char)r.dominio; buf[off++]=(unsigned char)r.clase; buf[off++]=(unsigned char)r.numero; buf[off++]=(unsigned char)r.intensidad; buf[off++]=0; buf[off++]=(unsigned char)ln; buf[off++]=0; buf[off++]=0; memcpy(buf+off,w,ln); off+=ln; } continue; }
        if(c=='\n'||c=='.'||c==';'||c==':'||c==','){ if(off+8>cap) return -1; buf[off++]=0;buf[off++]=0;buf[off++]=0;buf[off++]=0; buf[off++]=(c=='\n')?3:((c=='.'||c==';'||c==':')?2:1); buf[off++]=0;buf[off++]=0;buf[off++]=0; }
        p++; }
    return (int)off;
}

int obra_generar_desde_ir(const unsigned char *ir,size_t n,const char *salida,int tick,int an,int al,uint32_t semilla){
    /* formato: u32 count + registros (8 bytes + palabra) */
    E e; uint32_t count,i; size_t off=4;
    if(!ir || n<4 || !salida) return -1;
    count=(uint32_t)ir[0] | ((uint32_t)ir[1]<<8) | ((uint32_t)ir[2]<<16) | ((uint32_t)ir[3]<<24);
    memset(&e,0,sizeof(e));
    if(an<128) an=128;
    if(an>1600) an=1600;
    if(al<96) al=96;
    if(al>1200) al=1200;
    e.an=an; e.al=al; e.tick=tick; e.cx=an/2.0f; e.cy=al/2.0f; e.z=1.0f;
    e.opcap=(int)count+8; if(e.opcap<2048) e.opcap=2048; e.pcap=6000;
    e.ops=(Op*)calloc((size_t)e.opcap,sizeof(Op)); e.p=(P*)calloc((size_t)e.pcap,sizeof(P)); e.px=(unsigned char*)calloc((size_t)an*(size_t)al*3,1);
    if(!e.ops||!e.p||!e.px){ free(e.ops); free(e.p); free(e.px); return -1; }
    e.base=2166136261u;
    for(i=0;i<count && off+8<=n;i++){
        unsigned char dom=ir[off],cla=ir[off+1],num=ir[off+2],inten=ir[off+3],pausa=ir[off+4],ln=ir[off+5];
        off+=8; if(off+ln>n) break;
        if(e.opn<e.opcap){
            Op *o=&e.ops[e.opn++]; memset(o,0,sizeof(*o)); o->r.dominio=(dominio_poetico)dom; o->r.clase=(clase_palabra)cla; o->r.numero=(numero_palabra)num; o->r.intensidad=(int)inten; o->pausa=pausa;
            if(ln){ size_t j; for(j=0;j<ln && j+1<sizeof(o->w);j++) o->w[j]=(char)ir[off+j]; o->w[j]=0; }
        }
        if(!pausa && dom<16) e.dom[dom]++;
        off+=ln;
    }
    for(i=0;i<(uint32_t)e.opn;i++){ e.base^=(uint32_t)(unsigned char)e.ops[i].w[0]*((uint32_t)i+1); e.base*=16777619u; }
    { uint32_t corrida = semilla ? (semilla ^ (uint32_t)tick*1013u) : ((uint32_t)tick*1013u ^ (e.base*2654435761u));
      e.s = e.base ^ (corrida & 0xffu);
      e.l += ((float)(corrida & 0x1f) - 16.0f) * 0.002f;
      e.o += ((float)((corrida >> 8) & 0x1f) - 16.0f) * 0.002f;
    }
    e.ox = sinf((float)tick*0.05f)*8.0f; e.oy = cosf((float)tick*0.035f)*5.0f;
    elegir_topes(&e); fondo(&e);
    for(i=0;i<(uint32_t)e.opn;i++){
        if(e.ops[i].pausa){ int pasos=e.ops[i].pausa==3?8:(e.ops[i].pausa==2?5:2); for(int k=0;k<pasos;k++){ paso(&e); dib(&e);} continue; }
        aplicar_estilo(&e,e.ops[i].w); mutar_estado(&e,e.ops[i].r,e.ops[i].w); escena(&e,e.ops[i].r,e.ops[i].w,(int)i);
        for(int k=0;k<3+((int)i%2);k++){ paso(&e); dib(&e); }
    }
    e.ox = sinf((float)tick*0.05f)*(8.0f+e.es.energia*10.0f); e.oy = cosf((float)tick*0.035f)*(5.0f+e.es.energia*8.0f); e.v += (float)(tick%30)*0.01f*e.es.energia;
    for(int k=0;k<24+((tick*3)%36);k++){ paso(&e); dib(&e); }
    post(&e);
    { int rc=guardar(&e,salida); int np=0; for(i=0;i<(uint32_t)e.opn;i++) if(!e.ops[i].pausa) np++; free(e.ops); free(e.p); free(e.px); return rc==0?np:-1; }
}
int obra_generar_desde_texto_tick_tamano_semilla(const char *texto,const char *salida,int tick,int an,int al,uint32_t semilla){ E e; if(!texto||!salida) return -1; return generar(&e,texto,salida,tick,an,al,semilla); }
int obra_generar_desde_texto_tick_tamano(const char *texto,const char *salida,int tick,int an,int al){ return obra_generar_desde_texto_tick_tamano_semilla(texto,salida,tick,an,al,0); }
int obra_generar_desde_texto_tick(const char *texto,const char *salida,int tick){ return obra_generar_desde_texto_tick_tamano(texto,salida,tick,768,512); }
int obra_generar_desde_texto(const char *texto,const char *salida){ return obra_generar_desde_texto_tick(texto,salida,0); }
