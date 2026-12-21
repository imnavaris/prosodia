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
typedef struct { float difusion,brillo,contraste,caos,simetria,densidad,grano,niebla; unsigned char modo; } Estilo;
typedef struct { P p[4096]; int n; float g,v,l,o,cx,cy,z,h,wt,ws,fx,fy,fd; uint32_t s; unsigned char px[256][256][3]; Estilo es; unsigned char dom_prev; } E;

static uint32_t R(E *e){ uint32_t x=e->s?e->s:1; x^=x<<13; x^=x>>17; x^=x<<5; return e->s=x; }
static float rf(E *e,float a,float b){ return a+((float)(R(e)%10000)/10000.0f)*(b-a); }
static float cl(float v,float a,float b){ return v<a?a:(v>b?b:v); }
static void pon(E *e,int x,int y,int r,int g,int b,int a){ unsigned char *q; int sx=(int)((x-e->cx)*e->z+128), sy=(int)((y-e->cy)*e->z+128); if((unsigned)sx>255||(unsigned)sy>255) return; q=e->px[sy][sx]; q[0]=(unsigned char)((q[0]*(100-a)+r*a)/100); q[1]=(unsigned char)((q[1]*(100-a)+g*a)/100); q[2]=(unsigned char)((q[2]*(100-a)+b*a)/100); }
static void pons(E *e,int sx,int sy,int r,int g,int b,int a){ unsigned char *q; if((unsigned)sx>255||(unsigned)sy>255) return; q=e->px[sy][sx]; q[0]=(unsigned char)((q[0]*(100-a)+r*a)/100); q[1]=(unsigned char)((q[1]*(100-a)+g*a)/100); q[2]=(unsigned char)((q[2]*(100-a)+b*a)/100); }
static void cir(E *e,int cx,int cy,int ra,int r,int g,int b,int a){ int y,x,rr=ra<1?1:ra; for(y=cy-rr;y<=cy+rr;y++) for(x=cx-rr;x<=cx+rr;x++) if((x-cx)*(x-cx)+(y-cy)*(y-cy)<=rr*rr) pon(e,x,y,r,g,b,a); }
static void lin(E *e,int x0,int y0,int x1,int y1,int r,int g,int b,int a){ int dx=abs(x1-x0),sx=x0<x1?1:-1,dy=-abs(y1-y0),sy=y0<y1?1:-1,err=dx+dy; for(;;){ pon(e,x0,y0,r,g,b,a); if(x0==x1&&y0==y1) break; { int e2=2*err; if(e2>=dy){err+=dy;x0+=sx;} if(e2<=dx){err+=dx;y0+=sy;} } } }
static void luna(E *e,int cx,int cy,int r,int rr,int gg,int bb,int a){ int x,y,r2=r*4/5,dx=r/2; for(y=-r;y<=r;y++) for(x=-r;x<=r;x++) if(x*x+y*y<=r*r && (x-dx)*(x-dx)+y*y>=r2*r2) pon(e,cx+x,cy+y,rr,gg,bb,a); }
static void estrella(E *e,int cx,int cy,int r,int rr,int gg,int bb,int a){ int i; float r2=r*0.4f; for(i=0;i<10;i++){ float a0=-1.5707963f+i*0.6283185f,a1=a0+0.6283185f; float d0=(i%2)?r:r2,d1=((i+1)%2)?r:r2; lin(e,cx+(int)(cosf(a0)*d0),cy+(int)(sinf(a0)*d0),cx+(int)(cosf(a1)*d1),cy+(int)(sinf(a1)*d1),rr,gg,bb,a); } }
static void espiral(E *e,int cx,int cy,float r0,float r1,float vueltas,int rr,int gg,int bb,int a){ float t,paso=0.08f,max=6.2831853f*vueltas; int px=cx+(int)(cosf(0)*r0),py=cy+(int)(sinf(0)*r0); for(t=paso;t<=max;t+=paso){ float r=r0+(r1-r0)*(t/max); int nx=cx+(int)(cosf(t)*r), ny=cy+(int)(sinf(t)*r); lin(e,px,py,nx,ny,rr,gg,bb,a); px=nx; py=ny; } }
static int par(unsigned char a,unsigned char b,unsigned char x,unsigned char y){ return (a==x&&b==y)||(a==y&&b==x); }
static void comp(E *e,rasgos_poeticos r){ float k=0.04f+0.01f*r.intensidad; unsigned char d=(unsigned char)r.dominio,p=e->dom_prev; if(r.dominio==DOMINIO_TIERRA||r.dominio==DOMINIO_VIDA||r.dominio==DOMINIO_CUERPO) e->wt+=k; if(r.dominio==DOMINIO_AIRE||r.dominio==DOMINIO_LUZ||r.dominio==DOMINIO_TIEMPO||r.dominio==DOMINIO_SONIDO) e->ws+=k; if(r.dominio==DOMINIO_AGUA){ e->wt+=k*.5f; e->ws+=k*.3f; } if(r.dominio==DOMINIO_EMOCION||r.dominio==DOMINIO_CUERPO||r.dominio==DOMINIO_FORMA||r.dominio==DOMINIO_LUZ) e->fd=cl(e->fd+k*1.5f,0,1.5f);
    if(p&&p!=d){ e->es.contraste=cl(e->es.contraste+.02f,0,1); if(par(p,d,DOMINIO_LUZ,DOMINIO_SOMBRA)) e->es.contraste=cl(e->es.contraste+.18f,0,1); if(par(p,d,DOMINIO_FUEGO,DOMINIO_AGUA)){ e->es.niebla=cl(e->es.niebla+.12f,0,1); e->es.contraste=cl(e->es.contraste+.08f,0,1);} if(par(p,d,DOMINIO_VIDA,DOMINIO_MUERTE)) e->es.contraste=cl(e->es.contraste+.15f,0,1); if(par(p,d,DOMINIO_AIRE,DOMINIO_TIERRA)) e->es.densidad=cl(e->es.densidad+.08f,0,1); if(par(p,d,DOMINIO_EMOCION,DOMINIO_AGUA)) e->es.difusion=cl(e->es.difusion+.12f,0,1); if(par(p,d,DOMINIO_FUEGO,DOMINIO_SOMBRA)) e->es.brillo=cl(e->es.brillo+.12f,0,1); }
    e->dom_prev=d; e->h=cl(150.0f-e->wt*18.0f+e->ws*18.0f,72.0f,210.0f); e->fx=cl(128.0f+(e->ws-e->wt)*18.0f,72.0f,184.0f); e->fy=cl(e->h-18.0f+e->wt*10.0f,60.0f,190.0f); }
static void fondo(E *e){ int y,x,hz=(int)cl(e->h,40,220); for(y=0;y<256;y++){ int r,g,b; if(y<hz){ float k=(float)y/(float)(hz<1?1:hz); r=(int)(18+30*(1-k)+e->l*25-e->o*20+e->ws*8); g=(int)(28+45*(1-k)+e->l*18-e->o*18+e->ws*4); b=(int)(55+120*(1-k)+e->l*20-e->o*25+e->ws*10); } else { float k=((float)(y-hz))/(float)(256-hz<1?1:256-hz); r=(int)(35+35*k+e->o*20+e->wt*10-e->ws*6); g=(int)(30+28*k+e->l*8+e->wt*6-e->o*10); b=(int)(22+18*k+e->l*4-e->o*8); } { float d=fabsf((float)y-(float)hz); if(d<8){ float m=1.0f-d/8.0f; r+=(int)(25*m+e->l*30*m); g+=(int)(20*m+e->l*18*m); b+=(int)(15*m+e->l*10*m);} } r=(int)cl((float)r,0,255); g=(int)cl((float)g,0,255); b=(int)cl((float)b,0,255); for(x=0;x<256;x++) pons(e,x,y,r,g,b,100); } }
static void velar(E *e,int a){ int y,x; for(y=0;y<256;y++){ float t=(float)y/255.0f; int br=(int)(10+18*(1-t)+e->o*24), bg=(int)(12+20*(1-t)+e->l*8), bb=(int)(24+66*(1-t)+e->l*16); if(br>255)br=255; if(bg>255)bg=255; if(bb>255)bb=255; if(br<0)br=0; if(bg<0)bg=0; if(bb<0)bb=0; for(x=0;x<256;x++){ unsigned char *q=e->px[y][x]; q[0]=(unsigned char)((q[0]*(100-a)+br*a)/100); q[1]=(unsigned char)((q[1]*(100-a)+bg*a)/100); q[2]=(unsigned char)((q[2]*(100-a)+bb*a)/100); } } }

static int eq(const char*a,const char*b){ return strcmp(a,b)==0; }
static void aplicar_estilo_palabra(E *e,const char*w){
    if(eq(w,"acuarela")){ e->es.modo=1; e->es.difusion=cl(e->es.difusion+.35f,0,1); e->es.niebla=cl(e->es.niebla+.08f,0,1); }
    if(eq(w,"óleo")||eq(w,"oleo")){ e->es.modo=4; e->es.difusion=cl(e->es.difusion-.1f,0,1); e->es.contraste=cl(e->es.contraste+.18f,0,1); e->es.grano=cl(e->es.grano+.15f,0,1); }
    if(eq(w,"tinta")){ e->es.modo=2; e->es.contraste=cl(e->es.contraste+.3f,0,1); e->es.grano=cl(e->es.grano+.12f,0,1); e->es.difusion=cl(e->es.difusion-.1f,0,1); }
    if(eq(w,"neón")||eq(w,"neon")){ e->es.modo=3; e->es.brillo=cl(e->es.brillo+.4f,0,1); e->es.contraste=cl(e->es.contraste+.2f,0,1); }
    if(eq(w,"bruma")||eq(w,"niebla")){ e->es.niebla=cl(e->es.niebla+.28f,0,1); e->es.difusion=cl(e->es.difusion+.18f,0,1); }
    if(eq(w,"oscuro")||eq(w,"sombras")){ e->o+=.1f; e->es.contraste=cl(e->es.contraste+.1f,0,1); }
    if(eq(w,"brillante")||eq(w,"luz")){ e->l+=.12f; e->es.brillo=cl(e->es.brillo+.2f,0,1); }
    if(eq(w,"caos")) e->es.caos=cl(e->es.caos+.25f,0,1);
    if(eq(w,"calma")){ e->es.caos=cl(e->es.caos-.2f,0,1); e->es.simetria=cl(e->es.simetria+.2f,0,1); }
}

static void pal(E *e,const char *w,int idx){
    rasgos_poeticos r=clasificar_palabra(w); int i,c=1+(r.numero==NUMERO_PLURAL?8+r.intensidad*3:0)+(r.clase==CLASE_VERBO?5:0); uint32_t h=2166136261u; const char *q=w;
    aplicar_estilo_palabra(e,w); comp(e,r);
    while(*q){ h^=(unsigned char)*q++; h*=16777619u; }
    for(i=0;i<c;i++){
        P p; memset(&p,0,sizeof(p)); p.x=rf(e,20,236); p.y=rf(e,20,236); p.vx=rf(e,-1,1); p.vy=rf(e,-1,1); p.r=3.0f+r.intensidad+rf(e,0,4)+e->es.densidad*2.0f; p.vida=70.0f+(float)(h%140)+e->es.difusion*30.0f; p.d=r.dominio;
        if(r.dominio==DOMINIO_AGUA){ p.cr=40+(h%40); p.cg=110+(h%50); p.cb=200+(h%55); p.y=rf(e,e->h+10,244); p.vx=rf(e,-2.2f,2.2f); p.vy=rf(e,-.15f,.15f); if(i%5==0) lin(e,(int)p.x,(int)e->h+8+(i%3),(int)(p.x+p.vx*20),(int)e->h+8+(i%3),60,150,230,18); }
        else if(r.dominio==DOMINIO_FUEGO){ p.cr=240; p.cg=(unsigned char)(80+(R(e)%120)); p.cb=20; p.y=rf(e,e->h-10,245); p.vy=rf(e,-3.2f,-.6f); p.r+=2; e->l+=.02f; }
        else if(r.dominio==DOMINIO_AIRE){ p.cr=190; p.cg=225; p.cb=255; p.x=rf(e,-20,276); p.y=rf(e,10,e->h-10); p.vx=rf(e,0.8f,3.5f); p.vy=rf(e,-.2f,.2f); p.vida+=30; }
        else if(r.dominio==DOMINIO_TIERRA){ p.cr=80+(h%40); p.cg=120+(h%40); p.cb=55; p.y=rf(e,e->h+8,245); p.vy=rf(e,-.08f,.08f); if(i%4==0) cir(e,(int)p.x,(int)cl(e->h+25+rf(e,0,35),0,250),8+(int)(R(e)%18),50,90,40,18); }
        else if(r.dominio==DOMINIO_LUZ){ p.cr=255; p.cg=245; p.cb=180; p.r+=6; p.y=rf(e,20,e->h+20); e->l+=.08f; if((h&3)==0) luna(e,(int)p.x,(int)p.y,8+r.intensidad*3,255,245,190,18); else if((h&3)==1) estrella(e,(int)p.x,(int)p.y,7+r.intensidad*2,255,245,180,18); else cir(e,(int)p.x,(int)p.y,10+r.intensidad*4,255,240,170,10+(int)(e->es.brillo*10)); }
        else if(r.dominio==DOMINIO_SOMBRA||r.dominio==DOMINIO_MUERTE){ p.cr=20; p.cg=18; p.cb=35; p.y=rf(e,e->h-30,240); e->o+=.08f; p.vy=rf(e,-.1f,.3f); }
        else if(r.dominio==DOMINIO_CUERPO){ p.cr=215; p.cg=175; p.cb=145; p.x=rf(e,e->fx-40,e->fx+40); p.y=rf(e,e->fy-60,e->fy+70); }
        else if(r.dominio==DOMINIO_EMOCION){ p.cr=220; p.cg=70+(h%60); p.cb=120+(h%50); p.x=rf(e,e->fx-70,e->fx+70); p.y=rf(e,e->fy-70,e->fy+70); p.vx=rf(e,-.8f,.8f); p.vy=rf(e,-.8f,.8f); if((h&7)==0) espiral(e,(int)p.x,(int)p.y,2,10+r.intensidad*2,2,230,90,140,10); else cir(e,(int)p.x,(int)p.y,12+r.intensidad*3,220,80,130,6); }
        else if(r.dominio==DOMINIO_MOVIMIENTO){ p.cr=255; p.cg=215; p.cb=90; p.vx=rf(e,-5,5); p.vy=rf(e,-2.5f,2.5f); lin(e,(int)p.x,(int)p.y,(int)(p.x-p.vx*8),(int)(p.y-p.vy*8),255,210,90,12); }
        else if(r.dominio==DOMINIO_TIEMPO){ p.cr=210; p.cg=210; p.cb=230; p.y=rf(e,20,e->h-10); p.r=1.5f; p.vx=.25f; p.vy=0; }
        else if(r.dominio==DOMINIO_SONIDO){ p.cr=160; p.cg=215; p.cb=255; p.x=rf(e,e->fx-70,e->fx+70); p.y=rf(e,e->fy-70,e->fy+70); p.r=10.0f+i*2; p.vx=0; p.vy=0; }
        else if(r.dominio==DOMINIO_FORMA){ p.cr=235; p.cg=235; p.cb=235; p.x=rf(e,e->fx-50,e->fx+50); p.y=rf(e,e->fy-50,e->fy+50); p.vx=0; p.vy=0; }
        else if(r.dominio==DOMINIO_VIDA){ p.cr=80+(h%40); p.cg=200+(h%55); p.cb=90; p.y=rf(e,e->h-30,245); p.vy=rf(e,-1.5f,-.2f); if(i%3==0) lin(e,(int)p.x,(int)p.y,(int)(p.x+rf(e,-15,15)),(int)(p.y-rf(e,10,35)),60,170,70,16); }
        else { p.cr=(unsigned char)(100+(h%120)); p.cg=(unsigned char)(100+((h/7)%120)); p.cb=(unsigned char)(120+((h/13)%120)); }
        if(r.clase==CLASE_VERBO){ p.vx*=2.8f+e->es.caos; p.vy*=2.8f+e->es.caos; p.vida+=30; }
        if(r.clase==CLASE_ADJETIVO){ p.r+=3; p.cr=(unsigned char)((p.cr+255)/2); p.cg=(unsigned char)((p.cg+255)/2); }
        if(e->n<4096) e->p[e->n++]=p;
    }
    if(r.clase==CLASE_VERBO && r.dominio==DOMINIO_MOVIMIENTO) e->v+=.25f;
    if(r.clase==CLASE_VERBO && r.dominio==DOMINIO_MUERTE) e->g+=.06f;
    if(r.dominio==DOMINIO_AGUA) for(i=0;i<256;i+=8) pon(e,i,190+(int)(sinf((i+idx*20)*0.05f)*8),60,140,220,10);
    (void)idx;
}

static void paso(E *e){ int i; for(i=0;i<e->n;i++){ P *p=&e->p[i]; float t,pull; if(p->vida<=0) continue; t=(70.0f-p->vida)*0.08f; p->vy+=e->g; p->vx+=e->v*.01f; if(p->d==DOMINIO_FUEGO){ p->vy-=.12f; p->vx+=sinf(t+p->x*.05f)*.18f; }
    if(p->d==DOMINIO_AGUA){ float alvo=e->h+28.0f; if(p->y<e->h+4) p->vy+=0.08f; if(p->y>alvo) p->vy-=0.05f; p->vx+=sinf((p->y+t*8.0f)*.08f)*.25f; p->vx*=.985f; }
    if(p->d==DOMINIO_AIRE){ if(p->y>e->h-10) p->vy-=0.04f; p->vx+=.06f; p->vy+=sinf((p->x+t*10.0f)*.04f)*.08f; }
    if(p->d==DOMINIO_EMOCION){ p->vx+=sinf(t*1.7f+p->y*.03f)*.12f; p->vy+=cosf(t*1.3f+p->x*.03f)*.12f; }
    if(p->d==DOMINIO_MOVIMIENTO){ p->vx*=1.01f+e->es.caos*.01f; p->vy*=1.01f+e->es.caos*.01f; }
    if(p->d==DOMINIO_TIEMPO){ p->vx=0.35f+sinf(t*.2f)*.05f; p->vy=sinf(p->x*.06f)*.05f; }
    if(p->d==DOMINIO_VIDA){ p->vx+=sinf(t+p->y*.04f)*.06f; }
    pull=(p->d==DOMINIO_CUERPO||p->d==DOMINIO_EMOCION||p->d==DOMINIO_FORMA||p->d==DOMINIO_SONIDO)?(0.01f*e->fd):(0.002f*e->fd);
    p->vx+=(e->fx-p->x)*pull; p->vy+=(e->fy-p->y)*pull;
    p->x+=p->vx; p->y+=p->vy; if(p->x<0)p->x+=256; if(p->x>255)p->x-=256; if(p->y<0)p->y+=256; if(p->y>255)p->y-=256; p->vida-=1; } }

static void dib(E *e){ int i; for(i=0;i<e->n;i++){ P *p=&e->p[i]; int a,ra,j; float tx,ty; if(p->vida<=0) continue; a=(int)(8+p->vida*.18f+e->es.brillo*10.0f); if(a>56)a=56; ra=(int)(p->r*e->z); if(ra<1)ra=1; tx=p->x-p->vx*2.8f; ty=p->y-p->vy*2.8f; if(p->d==DOMINIO_SONIDO){ for(j=0;j<28;j++){ float ang=j*.2244f, rr=(p->r+(70-p->vida)*.5f); int aa=a-(int)(rr*.12f); if(aa<2) aa=2; pon(e,(int)(p->x+cosf(ang)*rr),(int)(p->y+sinf(ang)*rr),p->cr,p->cg,p->cb,aa); } }
    else if(p->d==DOMINIO_FORMA){ int k=(int)p->r; for(j=-k;j<=k;j++){ pon(e,(int)p->x+j,(int)p->y-k,p->cr,p->cg,p->cb,a); pon(e,(int)p->x+j,(int)p->y+k,p->cr,p->cg,p->cb,a); pon(e,(int)p->x-k,(int)p->y+j,p->cr,p->cg,p->cb,a); pon(e,(int)p->x+k,(int)p->y+j,p->cr,p->cg,p->cb,a); } cir(e,(int)p->x,(int)p->y,1,p->cr,p->cg,p->cb,a+8>60?60:a+8); }
    else if(e->es.modo==2){ lin(e,(int)tx,(int)ty,(int)p->x,(int)p->y,p->cr/3,p->cg/3,p->cb/3,a/2+10); pon(e,(int)p->x,(int)p->y,p->cr,p->cg,p->cb,a); }
    else if(e->es.modo==3){ cir(e,(int)p->x,(int)p->y,ra+3,p->cr,p->cg,p->cb,a/4+2); cir(e,(int)p->x,(int)p->y,ra,p->cr,p->cg,p->cb,a/2+4); pon(e,(int)p->x,(int)p->y,255,255,255,a/2+8); }
    else if(e->es.modo==1){ cir(e,(int)p->x,(int)p->y,ra+4,p->cr,p->cg,p->cb,a/5+2); cir(e,(int)p->x,(int)p->y,ra+2,p->cr,p->cg,p->cb,a/3+2); lin(e,(int)tx,(int)ty,(int)p->x,(int)p->y,p->cr,p->cg,p->cb,a/4+2); }
    else if(e->es.modo==4){ cir(e,(int)p->x,(int)p->y,ra+2,p->cr,p->cg,p->cb,a/2+6); cir(e,(int)p->x,(int)p->y,ra,p->cr,p->cg,p->cb,a/2+10); pon(e,(int)(p->x+1),(int)(p->y-1),255,255,240,a/5+2); }
    else { lin(e,(int)tx,(int)ty,(int)p->x,(int)p->y,p->cr,p->cg,p->cb,a/2+3); cir(e,(int)p->x,(int)p->y,ra,p->cr,p->cg,p->cb,a); if(p->vida>20) pon(e,(int)(p->x-p->vx*5.5f),(int)(p->y-p->vy*5.5f),p->cr,p->cg,p->cb,a/4+2); } } }

static void textura(E *e){ int y,x; if(e->es.grano<=0 && e->es.difusion<=0.2f) return; for(y=1;y<255;y++) for(x=1;x<255;x++){ unsigned char *q=e->px[y][x]; int n=((int)(R(e)%9)-4)*(int)(e->es.grano*8+e->es.difusion*3); int r=q[0]+n, g=q[1]+n, b=q[2]+n; q[0]=(unsigned char)(r<0?0:r>255?255:r); q[1]=(unsigned char)(g<0?0:g>255?255:g); q[2]=(unsigned char)(b<0?0:b>255?255:b); } }
static void ambiente(E *e){ int y,x; for(y=0;y<256;y++) for(x=0;x<256;x++){ int r=e->px[y][x][0]+(int)(e->l*18)-(int)(e->o*22), g=e->px[y][x][1]+(int)(e->l*16)-(int)(e->o*20), b=e->px[y][x][2]+(int)(e->l*10)-(int)(e->o*18); float dx=(x-128)/128.0f, dy=(y-128)/128.0f, v=1.0f-(dx*dx+dy*dy)*(0.35f+e->es.contraste*.25f); r=(int)(r*v); g=(int)(g*v); b=(int)(b*v); if(e->es.niebla>0){ r=(int)(r*(1-e->es.niebla)+200*e->es.niebla); g=(int)(g*(1-e->es.niebla)+210*e->es.niebla); b=(int)(b*(1-e->es.niebla)+230*e->es.niebla); } e->px[y][x][0]=(unsigned char)(r<0?0:r>255?255:r); e->px[y][x][1]=(unsigned char)(g<0?0:g>255?255:g); e->px[y][x][2]=(unsigned char)(b<0?0:b>255?255:b); } textura(e); }

static void copiar_palabra(const char *s,size_t n,char *out){ size_t i,j=0; for(i=0;i<n&&j+1<128;i++){ unsigned char c=(unsigned char)s[i]; if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||c>=128){ if(c>='A'&&c<='Z') c=(unsigned char)(c-'A'+'a'); out[j++]=(char)c; } } out[j]=0; }
static void guardar(E *e,const char *ruta){ FILE *f=fopen(ruta,"wb"); int y,x; if(!f) return; fprintf(f,"P6\n256 256\n255\n"); for(y=0;y<256;y++) for(x=0;x<256;x++){ fputc(e->px[y][x][0],f); fputc(e->px[y][x][1],f); fputc(e->px[y][x][2],f); } fclose(f); }
static void cam(E*e){ float zt=1.0f+e->es.brillo*0.3f-e->es.difusion*0.1f; e->z+=(zt-e->z)*0.02f; if(e->z<0.6f)e->z=0.6f; if(e->z>2.2f)e->z=2.2f; e->cx+=e->v*0.4f; e->cy+=e->g*8.0f; if(e->cx<-60)e->cx=-60; if(e->cx>316)e->cx=316; if(e->cy<-60)e->cy=-60; if(e->cy>316)e->cy=316; }
static void pausa(E*e,int n){ int i; for(i=0;i<n;i++){ cam(e); paso(e); velar(e,3+(i%2)+(int)(e->es.difusion*3)); dib(e); } }
static void marco(E*e,const char*salida,int k){ char ruta[512]; const char *ext=strstr(salida,".ppm"); int base=ext?(int)(ext-salida):(int)strlen(salida); snprintf(ruta,sizeof(ruta),"%.*s_%02d.ppm",base,salida,k); guardar(e,ruta); }

int obra_generar_desde_texto(const char *texto,const char *salida){
    E e; const char *p=texto; int total=0,verso=0; memset(&e,0,sizeof(e)); e.s=2166136261u; e.cx=128; e.cy=128; e.z=1.0f; e.h=150.0f; e.fx=128.0f; e.fy=118.0f; e.fd=0.15f; e.es.difusion=.35f; e.es.brillo=.35f; e.es.contraste=.2f; e.es.densidad=.3f;
    fondo(&e);
    while(*p){
        unsigned char c=(unsigned char)*p;
        if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||c>=128){
            const char *ini=p; char w[128]; while(*p && (((unsigned char)*p>='A'&&(unsigned char)*p<='Z')||((unsigned char)*p>='a'&&(unsigned char)*p<='z')||((unsigned char)*p)>=128)) p++; copiar_palabra(ini,(size_t)(p-ini),w);
            if(w[0]){ e.s^=(uint32_t)(unsigned char)w[0]*((uint32_t)verso+1); e.s*=16777619u; pal(&e,w,total); total++; pausa(&e,2+(total%3)); }
            continue;
        }
        if(c=='\n'){ verso++; e.cy+=12.0f; e.z+=0.02f; pausa(&e,8); if((verso%2)==0) marco(&e,salida,verso/2); }
        else if(c=='.' || c==';' || c==':'){ pausa(&e,10); e.v*=0.8f; e.z-=0.01f; }
        else if(c==','){ pausa(&e,4); e.cx+=2.0f; }
        else if(c=='!' ){ pausa(&e,6); e.v+=0.3f; e.l+=0.05f; e.z+=0.05f; }
        else if(c=='?' ){ pausa(&e,6); e.v*=-0.5f; e.cy-=6.0f; }
        p++;
    }
    pausa(&e,24); ambiente(&e); guardar(&e,salida); return total;
}
