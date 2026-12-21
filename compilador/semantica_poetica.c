#include <stddef.h>
#include <stdint.h>
#include <string.h>
typedef enum { DOMINIO_NINGUNO=0,DOMINIO_AGUA,DOMINIO_FUEGO,DOMINIO_AIRE,DOMINIO_TIERRA,DOMINIO_LUZ,DOMINIO_SOMBRA,DOMINIO_CUERPO,DOMINIO_EMOCION,DOMINIO_MOVIMIENTO,DOMINIO_TIEMPO,DOMINIO_SONIDO,DOMINIO_FORMA,DOMINIO_VIDA,DOMINIO_MUERTE } dominio_poetico;
typedef enum { CLASE_NINGUNA=0,CLASE_SUSTANTIVO,CLASE_VERBO,CLASE_ADJETIVO,CLASE_ADVERBIO,CLASE_OTRO } clase_palabra;
typedef enum { NUMERO_INDEFINIDO=0,NUMERO_SINGULAR,NUMERO_PLURAL } numero_palabra;
typedef struct { dominio_poetico dominio; clase_palabra clase; numero_palabra numero; int intensidad; } rasgos_poeticos;
typedef struct { const char *p; unsigned char d,i; } R;
static const R T[]={
#include "tabla_semantica.h"
};
static int eq(const char*a,const char*b){ return !strcmp(a,b); }
static int pre(const char*t,const char*p){ size_t n=strlen(p); return !strncmp(t,p,n); }
static int suf(const char*t,const char*s){ size_t a=strlen(t),b=strlen(s); return a>=b && !strcmp(t+a-b,s); }
static void minusc(const char *o,char*d,size_t c){ size_t j=0; for(size_t i=0;o[i]&&j+2<c;i++){ unsigned char x=(unsigned char)o[i]; if(x<=' '||strchr(",.;:!?\"'()[]",x)){continue;} if(x>='A'&&x<='Z'){ d[j++]=(char)(x-'A'+'a'); continue; } if(x==0xC3 && o[i+1]){ unsigned char y=(unsigned char)o[i+1]; if(y==0x81||y==0x89||y==0x8D||y==0x93||y==0x9A||y==0x91||y==0x9C){ d[j++]=(char)0xC3; d[j++]=(char)(y+0x20); i++; continue; } } d[j++]=(char)x; if(x>=0xC0) while(o[i+1] && (((unsigned char)o[i+1]&0xC0)==0x80) && j+1<c) d[j++]=o[++i]; } d[j]=0; }
static numero_palabra num(const char*p){ size_t n=strlen(p); if(n<2) return NUMERO_INDEFINIDO; if(suf(p,"ces")) return NUMERO_PLURAL; if(suf(p,"s")&&!suf(p,"ss")) return NUMERO_PLURAL; return NUMERO_SINGULAR; }
static clase_palabra cla(const char *p){ size_t n=strlen(p); const char*vs[]={"ando","iendo","yendo","aste","iste","amos","aron","ieron","aba","aban","ado","ada","ar","er","ir"}; const char*ad[]={"oso","osa","able","ible","nte","ivo","iva","dor"}; if(suf(p,"mente")&&n>5) return CLASE_ADVERBIO; for(size_t i=0;i<sizeof(vs)/sizeof(vs[0]);i++) if(n>strlen(vs[i])&&suf(p,vs[i])) return CLASE_VERBO; for(size_t i=0;i<sizeof(ad)/sizeof(ad[0]);i++) if(n>strlen(ad[i])&&suf(p,ad[i])) return CLASE_ADJETIVO; if(suf(p,"o")||suf(p,"a")||suf(p,"os")||suf(p,"as")||suf(p,"ción")||suf(p,"sion")||suf(p,"dad")) return CLASE_SUSTANTIVO; return CLASE_OTRO; }
static int inten(const char*p){ if(suf(p,"ísimo")||suf(p,"isimo")||suf(p,"ísima")||suf(p,"isima")||suf(p,"azo")||suf(p,"ote")) return 2; if(suf(p,"ito")||suf(p,"ita")||suf(p,"illo")||suf(p,"illa")) return -1; return 0; }
const char *nombre_dominio_poetico(dominio_poetico d){ static const char*n[]={"ninguno","agua","fuego","aire","tierra","luz","sombra","cuerpo","emocion","movimiento","tiempo","sonido","forma","vida","muerte"}; return (d>=0&&d<=14)?n[d]:n[0]; }
const char *nombre_clase_palabra(clase_palabra c){ static const char*n[]={"ninguna","sustantivo","verbo","adjetivo","adverbio","otro"}; return (c>=0&&c<=5)?n[c]:n[0]; }
const char *nombre_numero_palabra(numero_palabra n){ static const char*v[]={"indefinido","singular","plural"}; return (n>=0&&n<=2)?v[n]:v[0]; }
rasgos_poeticos clasificar_palabra(const char *palabra){ rasgos_poeticos r; char p[128]; const R*best=NULL; size_t m=0; memset(&r,0,sizeof(r)); if(!palabra) return r; minusc(palabra,p,sizeof(p)); if(!p[0]) return r; r.numero=num(p); r.clase=cla(p); r.intensidad=inten(p); for(size_t i=0;i<sizeof(T)/sizeof(T[0]);i++){ if(eq(p,T[i].p)){ best=&T[i]; break; } if(pre(p,T[i].p) && strlen(T[i].p)>m){ m=strlen(T[i].p); best=&T[i]; } } if(best){ r.dominio=(dominio_poetico)best->d; r.intensidad+=best->i; } if(r.clase==CLASE_VERBO && r.intensidad<1) r.intensidad=1; if(r.numero==NUMERO_PLURAL) r.intensidad++; if(r.intensidad<0) r.intensidad=0; if(r.intensidad>3) r.intensidad=3; return r; }
rasgos_poeticos clasificar_palabra_poetica(const char *palabra){ return clasificar_palabra(palabra); }
