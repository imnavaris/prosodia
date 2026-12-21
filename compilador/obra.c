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

#define W 768
#define H 512
typedef struct { float x,y,vx,vy,r,vida; unsigned char cr,cg,cb; dominio_poetico d; } P;
typedef struct { float difusion,brillo,contraste,caos,niebla; unsigned char modo; } Estilo;
typedef struct { P p[6000]; int n,dom[16],top1,top2; float g,v,l,o,cx,cy,z,h,fd; uint32_t s; unsigned char px[H][W][3]; Estilo es; } E;

static uint32_t R(E *e){ uint32_t x=e->s?e->s:1; x^=x<<13; x^=x>>17; x^=x<<5; return e->s=x; }
static float rf(E *e,float a,float b){ return a+((float)(R(e)%10000)/10000.0f)*(b-a); }
static float cl(float v,float a,float b){ return v<a?a:(v>b?b:v); }
static int eq(const char*a,const char*b){ return strcmp(a,b)==0; }
static uint32_t h32(uint32_t x){ x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; x^=x>>16; return x; }
static void pons(E *e,int sx,int sy,int r,int g,int b,int a){ unsigned char *q; int rr=r,gg=g,bb=b; if((unsigned)sx>=(unsigned)W||(unsigned)sy>=(unsigned)H) return; q=e->px[sy][sx]; if(e->es.modo==1 && a<40){ rr=(r*70+q[0]*30)/100; gg=(g*70+q[1]*30)/100; bb=(b*70+q[2]*30)/100; } if(e->es.modo==4 && a>30){ rr=(r*85+q[0]*15)/100; gg=(g*85+q[1]*15)/100; bb=(b*85+q[2]*15)/100; } q[0]=(unsigned char)((q[0]*(100-a)+rr*a)/100); q[1]=(unsigned char)((q[1]*(100-a)+gg*a)/100); q[2]=(unsigned char)((q[2]*(100-a)+bb*a)/100); }
static void pon(E *e,int x,int y,int r,int g,int b,int a){ int jx=((int)(h32((uint32_t)(x*73856093u)^(uint32_t)(y*19349663u)^e->s)&3u)-1); int jy=((int)(h32((uint32_t)(x*19349663u)^(uint32_t)(y*83492791u)^e->s^1u)&3u)-1); int sx=(int)((x-e->cx)*e->z+W/2)+jx, sy=(int)((y-e->cy)*e->z+H/2)+jy; if(a>4 && (h32((uint32_t)(x*13+y*7)^e->s)&7u)==0) a-=2; pons(e,sx,sy,r,g,b,a); }
static void cir(E *e,int cx,int cy,int ra,int r,int g,int b,int a){ int y,x,rr=ra<1?1:ra; for(y=cy-rr;y<=cy+rr;y++) for(x=cx-rr;x<=cx+rr;x++) if((x-cx)*(x-cx)+(y-cy)*(y-cy)<=rr*rr) pon(e,x,y,r,g,b,a); }
static void lin(E *e,int x0,int y0,int x1,int y1,int r,int g,int b,int a){ int dx=abs(x1-x0),sx=x0<x1?1:-1,dy=-abs(y1-y0),sy=y0<y1?1:-1,err=dx+dy; for(;;){ pon(e,x0,y0,r,g,b,a); if(x0==x1&&y0==y1) break; { int e2=2*err; if(e2>=dy){err+=dy;x0+=sx;} if(e2<=dx){err+=dx;y0+=sy;} } } }
static void mancha(E *e,int cx,int cy,int ra,int r,int g,int b,int a){ int y,x,rr=ra<1?1:ra; for(y=cy-rr-4;y<=cy+rr+4;y++) for(x=cx-rr-4;x<=cx+rr+4;x++){ float dx=(float)(x-cx),dy=(float)(y-cy),n=1.0f+((int)(h32((uint32_t)((x+cx)*11+(y+cy)*17)^e->s)&15u)-8)*(e->es.modo==2?0.012f:0.025f); float d2=(dx*dx+dy*dy)/(float)(rr*rr*n*n); if(d2<1.35f){ float t=1.0f-d2/1.35f; int aa=(int)(a*t*t*(0.82f+((h32((uint32_t)(x*3+y*5)^e->s)&15u)/100.0f))); if(e->es.modo==1) aa=(int)(aa*0.65f); if(e->es.modo==4) aa=(int)(aa*0.85f); if(aa>100) aa=100; if(aa>0) pon(e,x,y,r,g,b,aa); } } }
static void luna(E *e,int cx,int cy,int r,int rr,int gg,int bb,int a){ int x,y,r2=r*4/5,dx=r/2; for(y=-r;y<=r;y++) for(x=-r;x<=r;x++) if(x*x+y*y<=r*r && (x-dx)*(x-dx)+y*y>=r2*r2) pon(e,cx+x,cy+y,rr,gg,bb,a); }
static void estrella(E *e,int cx,int cy,int r,int rr,int gg,int bb,int a){ int i; float r2=r*0.4f; for(i=0;i<10;i++){ float a0=-1.5707963f+i*0.6283185f,a1=a0+0.6283185f; float d0=(i%2)?r:r2,d1=((i+1)%2)?r:r2; lin(e,cx+(int)(cosf(a0)*d0),cy+(int)(sinf(a0)*d0),cx+(int)(cosf(a1)*d1),cy+(int)(sinf(a1)*d1),rr,gg,bb,a); } }

static uint32_t semilla_corrida(void){ FILE*f=fopen("/dev/urandom","rb"); uint32_t s=0; if(f){ fread(&s,sizeof(s),1,f); fclose(f); } if(!s) s=1; return s; }
static void paleta(E *e,int *ar,int *ag,int *ab,int *br,int *bg,int *bb2){
    int t=e->top1,s=e->top2;
    if(t==DOMINIO_AGUA||s==DOMINIO_AGUA){ *ar=18;*ag=45;*ab=90; *br=30;*bg=120;*bb2=170; }
    if(t==DOMINIO_FUEGO||s==DOMINIO_FUEGO){ *ar=40;*ag=12;*ab=18; *br=180;*bg=70;*bb2=30; }
    if(t==DOMINIO_LUZ||s==DOMINIO_LUZ){ *ar=70;*ag=90;*ab=140; *br=240;*bg=210;*bb2=140; }
    if(t==DOMINIO_SOMBRA||t==DOMINIO_MUERTE){ *ar=10;*ag=10;*ab=20; *br=70;*bg=60;*bb2=90; }
    if(t==DOMINIO_TIERRA||t==DOMINIO_VIDA){ *ar=35;*ag=45;*ab=30; *br=90;*bg=140;*bb2=70; }
    if(t==DOMINIO_EMOCION){ *ar=45;*ag=20;*ab=45; *br=190;*bg=90;*bb2=120; }
    if(t==DOMINIO_AIRE){ *ar=40;*ag=70;*ab=120; *br=170;*bg=210;*bb2=240; }
    if((t==DOMINIO_FUEGO&&s==DOMINIO_AGUA)||(t==DOMINIO_AGUA&&s==DOMINIO_FUEGO)){ *ar=15;*ag=25;*ab=45; *br=180;*bg=90;*bb2=60; }
    if((t==DOMINIO_LUZ&&s==DOMINIO_SOMBRA)||(t==DOMINIO_SOMBRA&&s==DOMINIO_LUZ)){ *ar=8;*ag=10;*ab=25; *br=240;*bg=225;*bb2=170; }
}

static void fondo(E *e){ int y,x,ar=20,ag=24,ab=40,br=90,bg=120,bb=160,hz=(int)cl(e->h,120,H-120); paleta(e,&ar,&ag,&ab,&br,&bg,&bb); for(y=0;y<H;y++){ int r,g,b; if(y<hz){ float k=(float)y/(float)(hz<1?1:hz); r=(int)(ar+(br-ar)*k + e->l*40 - e->o*30); g=(int)(ag+(bg-ag)*k + e->l*25 - e->o*20); b=(int)(ab+(bb-ab)*k + e->l*20 - e->o*20); } else { float k=((float)(y-hz))/(float)(H-hz<1?1:H-hz); r=(int)(br*0.45f + 20*k + e->o*20); g=(int)(bg*0.45f + 25*k + e->l*8); b=(int)(bb*0.35f + 15*k); } r=(int)cl((float)r,0,255); g=(int)cl((float)g,0,255); b=(int)cl((float)b,0,255); for(x=0;x<W;x++){ float nx=(x-W*0.5f)/(W*0.5f); int rr=r+(int)(nx*8), gg=g+(int)(nx*4), bb2=b-(int)(nx*6); pons(e,x,y,(int)cl(rr,0,255),(int)cl(gg,0,255),(int)cl(bb2,0,255),100); } } for(x=0;x<W;x++){ int yy=hz+(int)(sinf(x*0.02f)*4); pons(e,x,yy,255,240,200,8); pons(e,x,yy+1,255,240,200,4); } }

static void aplicar_estilo(E *e,const char*w){ if(eq(w,"acuarela")){ e->es.modo=1; e->es.difusion=cl(e->es.difusion+.35f,0,1); e->es.niebla=cl(e->es.niebla+.08f,0,1);} if(eq(w,"óleo")||eq(w,"oleo")){ e->es.modo=4; e->es.contraste=cl(e->es.contraste+.2f,0,1);} if(eq(w,"tinta")){ e->es.modo=2; e->es.contraste=cl(e->es.contraste+.35f,0,1);} if(eq(w,"neón")||eq(w,"neon")){ e->es.modo=3; e->es.brillo=cl(e->es.brillo+.4f,0,1);} if(eq(w,"bruma")||eq(w,"niebla")){ e->es.niebla=cl(e->es.niebla+.28f,0,1);} if(eq(w,"oscuro")||eq(w,"sombras")) e->o+=.12f; if(eq(w,"brillante")||eq(w,"luz")) e->l+=.12f; if(eq(w,"caos")) e->es.caos=cl(e->es.caos+.3f,0,1); if(eq(w,"calma")) e->es.caos=cl(e->es.caos-.2f,0,1); }

static void escena(E *e,rasgos_poeticos r,int idx){ int i,c=1+r.intensidad+(r.numero==NUMERO_PLURAL?3:0); uint32_t h=2166136261u; (void)idx; for(i=0;i<c;i++){ P p; memset(&p,0,sizeof(p)); p.x=rf(e,60,W-60); p.y=rf(e,60,H-60); p.vx=rf(e,-.8f,.8f); p.vy=rf(e,-.8f,.8f); p.r=10+rf(e,0,18)+r.intensidad*3; p.vida=180+rf(e,0,160); p.d=r.dominio; h=h32(h^(uint32_t)i*97u^(uint32_t)r.dominio*131u);
        if(r.dominio==DOMINIO_AGUA){ p.cr=45+(h%35); p.cg=120+(h%60); p.cb=190+(h%50); p.y=rf(e,e->h+30,H-40); p.vx=rf(e,-1.6f,1.6f); p.vy=rf(e,-.05f,.05f); for(int k=0;k<6;k++) mancha(e,(int)(p.x+k*18-45),(int)(e->h+25+(k%3)*18),55+(int)(R(e)%40),55,140,210,8); }
        else if(r.dominio==DOMINIO_FUEGO){ p.cr=245; p.cg=(unsigned char)(100+(R(e)%100)); p.cb=35; p.y=rf(e,e->h-40,H-80); p.vy=rf(e,-1.8f,-.4f); e->l+=.015f; mancha(e,(int)p.x,(int)p.y,50+(int)(R(e)%50),240,120,40,10); }
        else if(r.dominio==DOMINIO_AIRE){ p.cr=210; p.cg=230; p.cb=245; p.y=rf(e,40,e->h-40); p.vx=rf(e,0.4f,1.6f); p.vy=rf(e,-.1f,.1f); mancha(e,(int)p.x,(int)p.y,90+(int)(R(e)%80),215,230,245,4); }
        else if(r.dominio==DOMINIO_TIERRA){ p.cr=85+(h%30); p.cg=115+(h%30); p.cb=60; p.y=rf(e,e->h+20,H-30); p.vx*=.1f; p.vy*=.1f; mancha(e,(int)p.x,(int)(e->h+60+rf(e,0,80)),90+(int)(R(e)%80),75,115,60,10); }
        else if(r.dominio==DOMINIO_LUZ){ p.cr=255; p.cg=245; p.cb=200; p.y=rf(e,60,e->h-20); e->l+=.04f; if(i==0) mancha(e,(int)rf(e,W*0.25f,W*0.75f),(int)rf(e,90,e->h-60),80+(int)(R(e)%50),255,240,200,14); if((h&3)==0) luna(e,(int)rf(e,W*0.2f,W*0.8f),(int)rf(e,80,e->h-80),30+R(e)%18,255,248,220,30); else if((h&3)==1) estrella(e,(int)p.x,(int)p.y,14+R(e)%10,255,248,210,35); }
        else if(r.dominio==DOMINIO_SOMBRA||r.dominio==DOMINIO_MUERTE){ p.cr=30; p.cg=25; p.cb=45; p.y=rf(e,e->h-60,H-50); e->o+=.04f; mancha(e,(int)p.x,(int)p.y,80+(int)(R(e)%70),25,22,40,10); }
        else if(r.dominio==DOMINIO_VIDA){ p.cr=80+(h%25); p.cg=175+(h%45); p.cb=85; p.y=rf(e,e->h-10,H-50); mancha(e,(int)p.x,(int)p.y,60+(int)(R(e)%50),75,175,85,9); if(i%2==0) for(int k=0;k<5;k++) lin(e,(int)p.x,(int)(e->h+40),(int)(p.x+rf(e,-60,60)),(int)(e->h-rf(e,40,160)),55,135,65,10); }
        else if(r.dominio==DOMINIO_EMOCION){ p.cr=215; p.cg=90+(h%60); p.cb=135+(h%40); mancha(e,(int)p.x,(int)p.y,90+(int)(R(e)%90),220,95,140,7); }
        else if(r.dominio==DOMINIO_CUERPO){ p.cr=220; p.cg=180; p.cb=150; p.x=rf(e,W*0.35f,W*0.65f); p.y=rf(e,H*0.25f,H*0.8f); mancha(e,(int)p.x,(int)p.y,60+(int)(R(e)%50),220,180,150,8); }
        else if(r.dominio==DOMINIO_MOVIMIENTO){ p.cr=255; p.cg=220; p.cb=120; p.vx=rf(e,-3,3); p.vy=rf(e,-1.5f,1.5f); for(int k=0;k<8;k++) lin(e,(int)(p.x-p.vx*k*10),(int)(p.y-p.vy*k*10),(int)(p.x-p.vx*(k+1)*10),(int)(p.y-p.vy*(k+1)*10),255,220,120,6); }
        else { p.cr=160+(h%70); p.cg=150+((h/7)%70); p.cb=170+((h/13)%70); mancha(e,(int)p.x,(int)p.y,70+(int)(R(e)%70),p.cr,p.cg,p.cb,6); }
        if(e->n<6000) e->p[e->n++]=p;
    }
}

static void paso(E *e){ int i; for(i=0;i<e->n;i++){ P *p=&e->p[i]; if(p->vida<=0) continue; p->vy+=e->g; p->vx+=e->v*.01f; if(p->d==DOMINIO_FUEGO) p->vy-=.08f; if(p->d==DOMINIO_AGUA){ if(p->y>e->h+10) p->vy-=.03f; p->vx*=.99f; } if(p->d==DOMINIO_AIRE) p->vx+=.03f; p->x+=p->vx; p->y+=p->vy; if(p->x<0)p->x+=W; if(p->x>W-1)p->x-=W; if(p->y<0)p->y+=H; if(p->y>H-1)p->y-=H; p->vida-=1; } }
static void dib(E *e){ int i; for(i=0;i<e->n;i++){ P *p=&e->p[i]; int a,ra; if(p->vida<=0) continue; a=(int)(10+p->vida*.18f+e->es.brillo*10); if(a>60)a=60; ra=(int)(p->r*e->z); if(ra<1)ra=1; if(e->es.modo==2) lin(e,(int)(p->x-p->vx*3),(int)(p->y-p->vy*3),(int)p->x,(int)p->y,p->cr/3,p->cg/3,p->cb/3,a);
        else if(e->es.modo==3){ cir(e,(int)p->x,(int)p->y,ra+3,p->cr,p->cg,p->cb,a/4+2); pon(e,(int)p->x,(int)p->y,255,255,255,a/2); }
        else if(e->es.modo==1) mancha(e,(int)p->x,(int)p->y,ra+4,p->cr,p->cg,p->cb,a/2);
        else if(e->es.modo==4) mancha(e,(int)p->x,(int)p->y,ra+2,p->cr,p->cg,p->cb,a/2+8);
        else { lin(e,(int)(p->x-p->vx*3),(int)(p->y-p->vy*3),(int)p->x,(int)p->y,p->cr,p->cg,p->cb,a/3); cir(e,(int)p->x,(int)p->y,ra,p->cr,p->cg,p->cb,a/2); } } }
static void post(E *e){ int y,x; if(e->es.modo==1||e->es.modo==4){ for(y=1;y<H-1;y++) for(x=1;x<W-1;x++){ int c; for(c=0;c<3;c++){ int v=(e->px[y][x][c]*60 + e->px[y][x-1][c]*10 + e->px[y][x+1][c]*10 + e->px[y-1][x][c]*10 + e->px[y+1][x][c]*10)/100; e->px[y][x][c]=(unsigned char)v; } } }
    for(y=0;y<H;y++) for(x=0;x<W;x++){ int r=e->px[y][x][0]+(int)(e->l*18)-(int)(e->o*20), g=e->px[y][x][1]+(int)(e->l*14)-(int)(e->o*18), b=e->px[y][x][2]+(int)(e->l*10)-(int)(e->o*16); float dx=(x-W/2)/(float)(W/2), dy=(y-H/2)/(float)(H/2), v=1.0f-(dx*dx+dy*dy)*(0.25f+e->es.contraste*.2f); r=(int)(r*v); g=(int)(g*v); b=(int)(b*v); if(e->es.niebla>0){ r=(int)(r*(1-e->es.niebla)+200*e->es.niebla); g=(int)(g*(1-e->es.niebla)+210*e->es.niebla); b=(int)(b*(1-e->es.niebla)+225*e->es.niebla);} { int n=((int)(h32((uint32_t)x*73856093u^(uint32_t)y*19349663u^e->s)&7)-3); r+=n; g+=n; b+=n; } e->px[y][x][0]=(unsigned char)cl((float)r,0,255); e->px[y][x][1]=(unsigned char)cl((float)g,0,255); e->px[y][x][2]=(unsigned char)cl((float)b,0,255);} }
static void copiar_palabra(const char *s,size_t n,char *out){ size_t i,j=0; for(i=0;i<n&&j+1<128;i++){ unsigned char c=(unsigned char)s[i]; if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||c>=128){ if(c>='A'&&c<='Z') c=(unsigned char)(c-'A'+'a'); out[j++]=(char)c; } } out[j]=0; }
static void guardar(E *e,const char *ruta){ FILE *f=fopen(ruta,"wb"); int y,x; if(!f) return; fprintf(f,"P6\n%d %d\n255\n",W,H); for(y=0;y<H;y++) for(x=0;x<W;x++){ fputc(e->px[y][x][0],f); fputc(e->px[y][x][1],f); fputc(e->px[y][x][2],f); } fclose(f); }
static void marco(E*e,const char*salida,int k){ char ruta[512]; const char *ext=strstr(salida,".ppm"); int base=ext?(int)(ext-salida):(int)strlen(salida); snprintf(ruta,sizeof(ruta),"%.*s_%02d.ppm",base,salida,k); guardar(e,ruta); }

int obra_generar_desde_texto(const char *texto,const char *salida){
    E e; const char *p=texto; int total=0,verso=0,i; uint32_t base=2166136261u,corrida=semilla_corrida(); memset(&e,0,sizeof(e)); e.cx=W/2; e.cy=H/2; e.z=1.0f; e.h=H*0.62f; e.es.difusion=.35f; e.es.brillo=.3f; e.es.contraste=.2f;
    for(i=0;i<16;i++) e.dom[i]=0;
    while(*p){ unsigned char c=(unsigned char)*p; if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||c>=128){ const char *ini=p; char w[128]; while(*p && (((unsigned char)*p>='A'&&(unsigned char)*p<='Z')||((unsigned char)*p>='a'&&(unsigned char)*p<='z')||((unsigned char)*p)>=128)) p++; copiar_palabra(ini,(size_t)(p-ini),w); if(w[0]){ rasgos_poeticos r=clasificar_palabra(w); e.dom[(int)r.dominio]++; aplicar_estilo(&e,w); base^=(uint32_t)(unsigned char)w[0]*((uint32_t)verso+1); base*=16777619u; } continue; } p++; }
    e.s = base ^ (corrida & 0xffu);
    e.l += ((float)(corrida & 0x1f) - 16.0f) * 0.003f;
    e.o += ((float)((corrida >> 8) & 0x1f) - 16.0f) * 0.003f;
    e.h += ((float)((corrida >> 16) & 0x1f) - 16.0f) * 0.8f;
    e.cx += ((float)((corrida >> 5) & 0xf) - 8.0f) * 1.5f;
    e.top1=DOMINIO_LUZ; e.top2=DOMINIO_AIRE; for(i=1;i<16;i++){ if(e.dom[i]>e.dom[e.top1]){ e.top2=e.top1; e.top1=i; } else if(i!=e.top1 && e.dom[i]>e.dom[e.top2]) e.top2=i; }
    fondo(&e); p=texto; verso=0;
    while(*p){ unsigned char c=(unsigned char)*p; if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||c>=128){ const char *ini=p; char w[128]; while(*p && (((unsigned char)*p>='A'&&(unsigned char)*p<='Z')||((unsigned char)*p>='a'&&(unsigned char)*p<='z')||((unsigned char)*p)>=128)) p++; copiar_palabra(ini,(size_t)(p-ini),w); if(w[0]){ rasgos_poeticos r=clasificar_palabra(w); escena(&e,r,total); total++; for(i=0;i<4+(total%3);i++){ paso(&e); dib(&e);} } continue; }
        if(c=='\n'){ verso++; for(i=0;i<10;i++){ paso(&e); dib(&e);} if((verso%2)==0) marco(&e,salida,verso/2); }
        else if(c=='.'||c==';'||c==':'){ for(i=0;i<8;i++){ paso(&e); dib(&e);} }
        else if(c==','){ for(i=0;i<3;i++){ paso(&e); dib(&e);} }
        p++; }
    for(i=0;i<30;i++){ paso(&e); dib(&e);} post(&e); guardar(&e,salida); return total;
}
