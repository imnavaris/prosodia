#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "semantica.h"

typedef struct { const char *p; unsigned char d,i,c,ef,pf; } R;
static const R T[]={
#include "tabla_semantica.h"
};

static unsigned char plegar_byte(unsigned char y){
    switch(y){
        case 0x81: case 0xA1: return 'a';
        case 0x89: case 0xA9: return 'e';
        case 0x8D: case 0xAD: return 'i';
        case 0x93: case 0xB3: return 'o';
        case 0x9A: case 0xBA: return 'u';
        case 0x9C: case 0xBC: return 'u';
        case 0x91: case 0xB1: return 'n';
        case 0x87: case 0xA7: return 's';
        default: return 0;
    }
}
static void plegar(const char *s,char*d,size_t cap){
    size_t j=0;
    for(size_t i=0; s[i] && j+1<cap; i++){
        unsigned char x=(unsigned char)s[i];
        if(x>='A'&&x<='Z'){ d[j++]=(char)(x-'A'+'a'); continue; }
        if(x==0xC3 && s[i+1]){
            unsigned char y=plegar_byte((unsigned char)s[i+1]);
            if(y){ d[j++]=y; i++; continue; }
        }
        if(x==0xE7){ d[j++]='s'; i++; continue; }
        d[j++]=(char)x;
    }
    d[j]=0;
}
static numero_palabra num(const char*p){
    size_t n=strlen(p);
    if(n<=3) return NUMERO_INDEFINIDO;
    size_t a=n-1;
    if(p[a]=='s'&&p[a-1]!='s'){
        char c=p[a-1];
        if(c=='a'||c=='e'||c=='i'||c=='o'||c=='u'||c=='r'||c=='l') return NUMERO_PLURAL;
    }
    return NUMERO_SINGULAR;
}
rasgos_poeticos clasificar_palabra(const char *palabra){
    rasgos_poeticos r; char p[128]; memset(&r,0,sizeof(r));
    if(!palabra) return r;
    plegar(palabra,p,sizeof(p));
    if(!p[0]) return r;
    r.numero=num(p);
    const R *best=NULL; size_t m=0;
    for(size_t i=0;i<sizeof(T)/sizeof(T[0]);i++){
        if(!T[i].p[0]) continue;
        if(!strcmp(p,T[i].p)){ best=&T[i]; break; }
        if(!T[i].d || !T[i].pf) continue;
        size_t n=strlen(T[i].p);
        if(n>m && n<strlen(p) && !strncmp(p,T[i].p,n)){ m=n; best=&T[i]; }
    }
    unsigned char fd=0,fc=0,fe=0; int fi=0;
    if(best){ fd=best->d; fi=best->i; fc=best->c; fe=best->ef; }
    if(!best || fc==CLASE_NINGUNA || fc==CLASE_OTRO){
        const R *mo=NULL; size_t mm=0;
        for(size_t i=0;i<sizeof(T)/sizeof(T[0]);i++){
            if(T[i].d || !T[i].p[0]) continue;
            if(!T[i].c && !T[i].i && !T[i].ef) continue;
            size_t n=strlen(T[i].p), a=strlen(p);
            if(a>=n && n>mm && !strcmp(p+a-n,T[i].p)){ mm=n; mo=&T[i]; }
        }
        if(mo){ if(mo->c) fc=mo->c; fi+=mo->i; if(mo->ef) fe=mo->ef; }
    }
    r.dominio=(dominio_poetico)fd; r.intensidad+=fi; r.clase=(clase_palabra)fc; r.efecto=fe;
    if(r.clase==CLASE_VERBO && r.intensidad<1) r.intensidad=1;
    if(r.numero==NUMERO_PLURAL) r.intensidad++;
    if(r.intensidad<0) r.intensidad=0;
    if(r.intensidad>3) r.intensidad=3;
    return r;
}
const char *nombre_dominio_poetico(dominio_poetico d){ static const char*n[]={"ninguno","agua","fuego","aire","tierra","luz","sombra","cuerpo","emocion","movimiento","tiempo","sonido","forma","vida","muerte"}; return (d>=0&&d<=14)?n[d]:n[0]; }
const char *nombre_clase_palabra(clase_palabra c){ static const char*n[]={"ninguna","sustantivo","verbo","adjetivo","adverbio","otro"}; return (c>=0&&c<=5)?n[c]:n[0]; }
const char *nombre_numero_palabra(numero_palabra n){ static const char*v[]={"indefinido","singular","plural"}; return (n>=0&&n<=2)?v[n]:v[0]; }