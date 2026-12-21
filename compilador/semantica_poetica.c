#include <stddef.h>
#include <stdint.h>
#include <string.h>
typedef enum { DOMINIO_NINGUNO=0,DOMINIO_AGUA,DOMINIO_FUEGO,DOMINIO_AIRE,DOMINIO_TIERRA,DOMINIO_LUZ,DOMINIO_SOMBRA,DOMINIO_CUERPO,DOMINIO_EMOCION,DOMINIO_MOVIMIENTO,DOMINIO_TIEMPO,DOMINIO_SONIDO,DOMINIO_FORMA,DOMINIO_VIDA,DOMINIO_MUERTE } dominio_poetico;
typedef enum { CLASE_NINGUNA=0,CLASE_SUSTANTIVO,CLASE_VERBO,CLASE_ADJETIVO,CLASE_ADVERBIO,CLASE_OTRO } clase_palabra;
typedef enum { NUMERO_INDEFINIDO=0,NUMERO_SINGULAR,NUMERO_PLURAL } numero_palabra;
typedef struct { dominio_poetico dominio; clase_palabra clase; numero_palabra numero; int intensidad; } rasgos_poeticos;
typedef struct { const char *p; unsigned char d,i; } R;
static const R T[]={
{"agua",1,2},{"mar",1,3},{"ocea",1,2},{"ola",1,2},{"rio",1,2},{"rí",1,2},{"lluv",1,2},{"llant",1,2},{"lagrim",1,2},{"lágrim",1,2},{"espum",1,1},{"niebl",1,1},{"roci",1,1},{"rocí",1,1},{"fuent",1,2},{"naveg",1,1},
{"fueg",2,3},{"llam",2,3},{"bras",2,2},{"ceniz",2,1},{"incendi",2,3},{"chisp",2,1},{"sol",2,3},{"ard",2,2},{"hum",2,1},{"quem",2,2},
{"aire",3,2},{"vient",3,2},{"bris",3,1},{"sopl",3,1},{"alient",3,2},{"ciel",3,2},{"nub",3,1},{"hurac",3,3},{"torment",3,3},{"vol",3,1},
{"tierr",4,2},{"piedr",4,2},{"mont",4,2},{"barro",4,1},{"polv",4,1},{"raiz",4,2},{"raíz",4,2},{"bosqu",4,2},{"selv",4,2},{"jardin",4,1},{"jardín",4,1},{"flor",4,1},{"arbol",4,2},{"árbol",4,2},
{"luz",5,3},{"clar",5,2},{"brill",5,2},{"auror",5,2},{"relamp",5,3},{"relámp",5,3},{"ray",5,2},
{"sombr",6,2},{"noch",6,2},{"oscur",6,3},{"tiniebl",6,3},{"negr",6,2},{"penumbr",6,2},
{"man",7,1},{"oj",7,1},{"mir",7,1},{"piel",7,1},{"sangr",7,2},{"corazon",7,2},{"corazón",7,2},{"boc",7,1},{"voz",7,2},{"cuerp",7,2},
{"amor",8,3},{"mied",8,2},{"temor",8,2},{"pavor",8,3},{"dolor",8,2},{"alegr",8,2},{"trist",8,2},{"odi",8,2},{"pena",8,2},{"dese",8,2},{"soled",8,2},{"esper",8,2},{"invit",8,2},
{"mov",9,2},{"corr",9,2},{"cae",9,2},{"caid",9,2},{"caí",9,2},{"salt",9,2},{"gir",9,1},{"camin",9,1},{"danz",9,2},{"bail",9,2},{"vuel",9,2},{"pas",9,1},{"propag",9,2},
{"tiemp",10,2},{"hor",10,1},{"ayer",10,1},{"mañan",10,1},{"siempr",10,2},{"nunc",10,2},{"sigl",10,3},{"instant",10,1},{"azar",10,2},
{"son",11,1},{"cant",11,2},{"grit",11,2},{"ruid",11,1},{"silenc",11,2},{"music",11,2},{"músic",11,2},{"tambor",11,2},{"eco",11,1},
{"form",12,1},{"circul",12,1},{"círcul",12,1},{"esfer",12,2},{"line",12,1},{"líne",12,1},{"punt",12,1},{"cuadr",12,1},
{"vid",13,3},{"viv",13,2},{"nac",13,2},{"crec",13,2},{"semill",13,2},
{"muert",14,3},{"mor",14,3},{"tumb",14,2},{"ruin",14,2},{"fin",14,2}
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
