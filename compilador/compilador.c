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
#include <time.h>
#include "texto.h"

typedef unsigned char u8;

extern const u8 corredor_inicio[];
extern const u8 corredor_fin[];

typedef enum { DOMINIO_NINGUNO=0,DOMINIO_AGUA,DOMINIO_FUEGO,DOMINIO_AIRE,DOMINIO_TIERRA,DOMINIO_LUZ,DOMINIO_SOMBRA,DOMINIO_CUERPO,DOMINIO_EMOCION,DOMINIO_MOVIMIENTO,DOMINIO_TIEMPO,DOMINIO_SONIDO,DOMINIO_FORMA,DOMINIO_VIDA,DOMINIO_MUERTE } dominio_poetico;
typedef enum { CLASE_NINGUNA=0,CLASE_SUSTANTIVO,CLASE_VERBO,CLASE_ADJETIVO,CLASE_ADVERBIO,CLASE_OTRO } clase_palabra;
typedef enum { NUMERO_INDEFINIDO=0,NUMERO_SINGULAR,NUMERO_PLURAL } numero_palabra;
typedef struct { dominio_poetico dominio; clase_palabra clase; numero_palabra numero; int intensidad; } rasgos_poeticos;
rasgos_poeticos clasificar_palabra(const char *palabra);
int obra_generar_desde_texto(const char *texto, const char *salida);
int obra_generar_desde_texto_tick(const char *texto, const char *salida, int tick);
int obra_generar_desde_texto_tick_tamano(const char *texto, const char *salida, int tick, int an, int al);
int obra_generar_desde_texto_tick_tamano_semilla(const char *texto, const char *salida, int tick, int an, int al, unsigned int semilla);
int obra_ir_desde_texto(const char *texto,unsigned char *buf,size_t cap);
int obra_generar_desde_ir(const unsigned char *ir,size_t n,const char *salida,int tick,int an,int al,unsigned int semilla);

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

static unsigned int semilla_azar(void){ FILE*f=fopen("/dev/urandom","rb"); unsigned int s=0; if(f){ if(fread(&s,sizeof(s),1,f)!=1) s=0; fclose(f); } if(!s) s=(unsigned int)time(NULL); return s; }

static int ejecutar_programa(const char *entrada, const char *salida, int an, int al, unsigned int semilla, int azar) {
    size_t largo = 0;
    u8 *texto = leer_archivo(entrada, &largo);
    int n;
    if (!texto) {
        fprintf(stderr, "No se pudo leer %s\n", entrada);
        return 1;
    }
    if(azar && semilla==0) semilla=semilla_azar();
    n = obra_generar_desde_texto_tick_tamano_semilla((const char *)texto, salida, 0, an, al, semilla);
    free(texto);
    if (n < 0) { fprintf(stderr, "No se pudo escribir %s\n", salida); return 1; }
    fprintf(stderr, "prosodia: %d palabras activas -> %s (semilla %u)\n", n, salida, semilla);
    return 0;
}

static void escribir_u32(FILE *f, uint32_t v){ unsigned char b[4]; b[0]=(unsigned char)v; b[1]=(unsigned char)(v>>8); b[2]=(unsigned char)(v>>16); b[3]=(unsigned char)(v>>24); fwrite(b,1,4,f); }
static int compilar_a_archivo(const char *entrada, const char *salida) {
    size_t largo;
    u8 *texto = leer_archivo(entrada, &largo);
    size_t tam_corredor;
    size_t marca_largo;
    const char *marca = "PROSODIA_OBRA\n";
    const char *ir = "PROSODIA_IR1\n";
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
    fwrite(ir, 1, strlen(ir), f);
    {
        /* cuenta ops */
        size_t i=0; uint32_t n=0;
        while(i<largo){
            unsigned char c=texto[i];
            if(prosodia_es_letra(c)){
                size_t ini=i; char w[128]; rasgos_poeticos r;
                while(i<largo && prosodia_es_letra(texto[i])) i++;
                prosodia_copiar_palabra((const char*)texto+ini,i-ini,w,sizeof(w));
                r=clasificar_palabra(w);
                if(r.dominio==DOMINIO_NINGUNO){ int es_ascii=1; size_t ln=strlen(w); for(size_t k=0;w[k];k++){ if((unsigned char)w[k]>=128){ es_ascii=0; break; } } if(es_ascii){ static const char *en[]={"the","and","you","your","with","that","this","from","have","are","was","were","been","not","but","what","all","can","had","her","his","one","our","out","for","she","they","them","their","there","then","when","who","will","would","into","about","just","like","more","some","than","very","over","also","after","back","only","know","time","could","make","made","want","give","even","most","much","many","well","hello","world","love","dark","light","night","dream","life","death","soul","heart","eyes","fire","water","sky","wind","rain","blood","moon","sun","star","black","white","blue","red","green","it","its","my","we","us","be","if","or","an","as","at","by","up","so","on","in","to","of","he","i","me","do","did","does","is","am","english","spanish",0}; int bloqueada=0; for(int k=0;en[k];k++) if(strcmp(w,en[k])==0){ bloqueada=1; break; } if(!bloqueada){ const char *esuf[]={"ing","tion","ness","ment","ful","less","ous","ish","ght","ould","lly",0}; for(int k=0;esuf[k];k++){ size_t m=strlen(esuf[k]); if(ln>m+2 && strcmp(w+ln-m,esuf[k])==0){ bloqueada=1; break; } } } if(bloqueada) continue; if(!prosodia_parece_espanol(w)) continue; } }
                n++; continue;
            }
            if(c=='\n'||c=='.'||c==';'||c==':'||c==',') n++;
            i++;
        }
        escribir_u32(f,n);
        i=0;
        while(i<largo){
            unsigned char c=texto[i];
            if(prosodia_es_letra(c)){
                size_t ini=i; char w[128]; rasgos_poeticos r; unsigned char rec[8]; size_t ln;
                while(i<largo && prosodia_es_letra(texto[i])) i++;
                prosodia_copiar_palabra((const char*)texto+ini,i-ini,w,sizeof(w));
                r=clasificar_palabra(w);
                if(r.dominio==DOMINIO_NINGUNO){ int es_ascii=1; size_t ln2=strlen(w); for(size_t k=0;w[k];k++){ if((unsigned char)w[k]>=128){ es_ascii=0; break; } } if(es_ascii){ static const char *en[]={"the","and","you","your","with","that","this","from","have","are","was","were","been","not","but","what","all","can","had","her","his","one","our","out","for","she","they","them","their","there","then","when","who","will","would","into","about","just","like","more","some","than","very","over","also","after","back","only","know","time","could","make","made","want","give","even","most","much","many","well","hello","world","love","dark","light","night","dream","life","death","soul","heart","eyes","fire","water","sky","wind","rain","blood","moon","sun","star","black","white","blue","red","green","it","its","my","we","us","be","if","or","an","as","at","by","up","so","on","in","to","of","he","i","me","do","did","does","is","am","english","spanish",0}; int bloqueada=0; for(int k=0;en[k];k++) if(strcmp(w,en[k])==0){ bloqueada=1; break; } if(!bloqueada){ const char *esuf[]={"ing","tion","ness","ment","ful","less","ous","ish","ght","ould","lly",0}; for(int k=0;esuf[k];k++){ size_t m=strlen(esuf[k]); if(ln2>m+2 && strcmp(w+ln2-m,esuf[k])==0){ bloqueada=1; break; } } } if(bloqueada) continue; if(!prosodia_parece_espanol(w)) continue; } }
                ln=strlen(w); if(ln>63) ln=63;
                rec[0]=(unsigned char)r.dominio; rec[1]=(unsigned char)r.clase; rec[2]=(unsigned char)r.numero; rec[3]=(unsigned char)r.intensidad; rec[4]=0; rec[5]=(unsigned char)ln; rec[6]=0; rec[7]=0;
                fwrite(rec,1,8,f); fwrite(w,1,ln,f);
                continue;
            }
            if(c=='\n'||c=='.'||c==';'||c==':'||c==','){
                unsigned char rec[8]; rec[0]=0; rec[1]=0; rec[2]=0; rec[3]=0; rec[4]=(c=='\n')?3:((c=='.'||c==';'||c==':')?2:1); rec[5]=0; rec[6]=0; rec[7]=0;
                fwrite(rec,1,8,f);
            }
            i++;
        }
    }
    fwrite(marca, 1, marca_largo, f);
    fwrite(texto, 1, largo, f);
    if (fclose(f) != 0) { free(texto); fprintf(stderr, "No se pudo escribir %s\n", salida); return 1; }
    chmod(salida, 0755);
    free(texto);
    fprintf(stderr, "prosodia: obra empaquetada -> %s\n", salida);
    return 0;
}

static int analizar_poema(const char *entrada, int mostrar_ops) {
    size_t largo = 0;
    u8 *texto = leer_archivo(entrada, &largo);
    size_t i = 0;
    size_t tokens = 0;
    size_t activas = 0;
    size_t pausas = 0;
    size_t saltos = 0;
    if (!texto) {
        fprintf(stderr, "No se pudo leer %s\n", entrada);
        return 1;
    }
    while (i < largo) {
        unsigned char c = texto[i];
        if (prosodia_es_letra(c)) {
            size_t ini=i; char w[128]; rasgos_poeticos r;
            while (i < largo && prosodia_es_letra(texto[i])) i++;
            tokens++;
            prosodia_copiar_palabra((const char*)texto+ini, i-ini, w, sizeof(w));
            r = clasificar_palabra(w);
            if(r.dominio==DOMINIO_NINGUNO){
                int es_ascii=1; size_t n=strlen(w);
                for(size_t k=0;w[k];k++){ if((unsigned char)w[k]>=128){ es_ascii=0; break; } }
                if(es_ascii){
                    static const char *en[]={"the","and","you","your","with","that","this","from","have","are","was","were","been","not","but","what","all","can","had","her","his","one","our","out","for","she","they","them","their","there","then","when","who","will","would","into","about","just","like","more","some","than","very","over","also","after","back","only","know","time","could","make","made","want","give","even","most","much","many","well","hello","world","love","dark","light","night","dream","life","death","soul","heart","eyes","fire","water","sky","wind","rain","blood","moon","sun","star","black","white","blue","red","green","it","its","my","we","us","be","if","or","an","as","at","by","up","so","on","in","to","of","he","i","me","do","did","does","is","am","english","spanish",0};
                    int bloqueada=0;
                    for(int k=0;en[k];k++) if(strcmp(w,en[k])==0){ bloqueada=1; break; }
                    if(!bloqueada){ const char *esuf[]={"ing","tion","ness","ment","ful","less","ous","ish","ght","ould","lly",0}; for(int k=0;esuf[k];k++){ size_t m=strlen(esuf[k]); if(n>m+2 && strcmp(w+n-m,esuf[k])==0){ bloqueada=1; break; } } }
                    if(bloqueada){ saltos++; if(mostrar_ops) printf("skip\t%s\tingles\n", w); continue; }
                }
                if(es_ascii && !prosodia_parece_espanol(w)){ saltos++; if(mostrar_ops) printf("skip\t%s\textranjera\n", w); continue; }
            }
            activas++;
            if(mostrar_ops) printf("op\t%s\t%d\t%d\t%d\t%d\n", w, (int)r.dominio, (int)r.clase, (int)r.numero, r.intensidad);
            continue;
        }
        if(c=='\n' || c=='.' || c==';' || c==':' || c==','){
            pausas++;
            if(mostrar_ops) printf("pausa\t%c\n", c=='\n' ? 'n' : c);
        }
        i++;
    }
    printf("POEMA %zu tokens %zu activas %zu pausas %zu saltos\n", tokens, activas, pausas, saltos);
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
        "body{margin:0;background:#0f0f10;color:#eee;font:15px/1.5 Georgia,serif;display:grid;grid-template-columns:minmax(280px,1fr) 1.2fr;min-height:100vh}"
        "#izq{display:flex;flex-direction:column;min-height:100vh;border-right:1px solid #222}"
        "textarea{flex:1;width:100%;border:0;outline:0;resize:none;padding:24px;background:#141414;color:#f2f2f2;font:20px/1.7 Georgia,serif;box-sizing:border-box}"
        "#bar{display:flex;gap:10px;align-items:center;flex-wrap:wrap;padding:10px 14px;background:#161616;border-top:1px solid #222;font:12px/1.2 ui-monospace,monospace;color:#bbb}"
        "#bar label{display:flex;gap:6px;align-items:center}#bar input{width:72px;background:#0f0f0f;color:#eee;border:1px solid #333;padding:4px 6px}"
        "#bar button{background:#222;color:#eee;border:1px solid #3a3a3a;padding:6px 10px;cursor:pointer}"
        "#p{display:flex;align-items:center;justify-content:center;background:#0b0b0b;padding:16px;box-sizing:border-box;min-height:100vh}"
        "canvas{max-width:100%;max-height:95vh;box-shadow:0 10px 40px rgba(0,0,0,.5);background:#000}"
        "@media(max-width:900px){body{grid-template-columns:1fr}#izq{min-height:45vh}#p{min-height:45vh}}"
        "</style></head><body>"
        "<div id=izq><textarea id=t placeholder='Escribí tu poema acá...'></textarea>"
        "<div id=bar><span id=st>palabras 0 · tick 0</span><label>ancho<input id=w type=number min=128 max=1600 value=768></label><label>alto<input id=h type=number min=96 max=1200 value=512></label><label>semilla<input id=sd type=number min=0 value=0></label><label>modo<select id=modo><option value=vivo>vivo</option><option value=fijo>fijo</option><option value=azar>azar</option></select></label><button id=pausa>pausa</button><button id=png>png</button><button id=link>link</button></div></div>"
        "<div id=p><canvas id=c></canvas></div>"
        "<script>const t=document.getElementById('t'),cv=document.getElementById('c'),cx=cv.getContext('2d'),st=document.getElementById('st'),W=document.getElementById('w'),H=document.getElementById('h'),SD=document.getElementById('sd'),MO=document.getElementById('modo'),bp=document.getElementById('pausa'),bg=document.getElementById('png'),bl=document.getElementById('link');let tm,ult='',tick=0,busy=false,pend=false,pausa=false;const preset='se propaga, me invita, existe y baila de nuevo.\\nel tiempo es azaroso ante los ojos del miedo';try{const q=new URLSearchParams(location.search);const s=JSON.parse(localStorage.getItem('prosodia_vivo')||'{}');t.value=q.get('p')||s.t||preset;W.value=q.get('w')||s.w||768;H.value=q.get('h')||s.h||512;SD.value=q.get('r')||s.r||0;MO.value=q.get('modo')||s.modo||'vivo';}catch(e){t.value=preset;}function guardar(){try{localStorage.setItem('prosodia_vivo',JSON.stringify({t:t.value,w:W.value,h:H.value,r:SD.value,modo:MO.value}));}catch(e){}}function palabras(v){const m=v.match(/[A-Za-zÀ-ÿ]+/g);return m?m.length:0;}async function r(force){const v=t.value,w=+W.value||768,h=+H.value||512,sd0=+SD.value||0,modo=MO.value||'vivo';const sd=modo==='azar'?(Math.floor(Math.random()*1e9)+1):sd0;const tck=modo==='fijo'?0:(tick++);if(!force&&v===ult&&modo!=='azar'&&modo!=='vivo')return;ult=v;if(busy){pend=true;return;}busy=true;try{const b=await fetch('/render?p='+encodeURIComponent(v)+'&t='+tck+'&w='+w+'&h='+h+'&r='+sd);if(!b.ok)return;const a=await b.arrayBuffer();const d=new Uint8Array(a);if(d.length<16||d[0]!=80)return;let p=0;function nl(){let s='';while(p<d.length&&d[p]!=10)s+=String.fromCharCode(d[p++]);p++;return s;}nl();const wh=nl().trim().split(/\\s+/);const nw=+wh[0],nh=+wh[1];nl();if(cv.width!==nw||cv.height!==nh){cv.width=nw;cv.height=nh;}const im=cx.createImageData(nw,nh);for(let j=0;j<im.data.length&&p<d.length;j+=4){im.data[j]=d[p++];im.data[j+1]=d[p++];im.data[j+2]=d[p++];im.data[j+3]=255;}cx.putImageData(im,0,0);st.textContent='palabras '+palabras(v)+' · tick '+tck+' · '+nw+'x'+nh+' · semilla '+sd+' · '+modo+(pausa?' · pausa':'');}finally{busy=false;if(pend){pend=false;r(true);}}}t.addEventListener('input',()=>{guardar();clearTimeout(tm);tm=setTimeout(()=>r(false),120);});W.addEventListener('change',()=>{guardar();r(true);});H.addEventListener('change',()=>{guardar();r(true);});SD.addEventListener('change',()=>{guardar();r(true);});MO.addEventListener('change',()=>{guardar();r(true);});bp.addEventListener('click',()=>{pausa=!pausa;bp.textContent=pausa?'seguir':'pausa';r(true);});bg.addEventListener('click',()=>{const a=document.createElement('a');a.download='prosodia.png';a.href=cv.toDataURL('image/png');a.click();});bl.addEventListener('click',()=>{const u=new URL(location.href);u.searchParams.set('p',t.value);u.searchParams.set('w',W.value);u.searchParams.set('h',H.value);u.searchParams.set('r',SD.value);u.searchParams.set('modo',MO.value);navigator.clipboard.writeText(u.toString());st.textContent=st.textContent+' · link copiado';});setInterval(()=>{if(!pausa && MO.value!=='fijo')r(true);},220);r(true);</script>"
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
        if(rn>=sizeof(req)-1){ const char *e413="HTTP/1.1 414 URI Too Long\r\nConnection: close\r\nContent-Length: 0\r\n\r\n"; enviar_todo(c,e413,strlen(e413)); close(c); continue; }
        if(strncmp(req,"GET ",4)!=0){ const char *e405="HTTP/1.1 405 Method Not Allowed\r\nConnection: close\r\nContent-Length: 0\r\n\r\n"; enviar_todo(c,e405,strlen(e405)); close(c); continue; }
        if(strncmp(req,"GET /render?",12)==0){
            const char *q=req+12; const char *e=q; unsigned int sem=0;
            static char poema_cache[8192]; static unsigned char ir_cache[65536]; static int ir_n=0; static int can=0,cal=0; static unsigned int csem=0;
            while(*e && *e!=' ' && *e!='\r' && *e!='\n') e++;
            { const char *p=q; while(p<e){
                const char *amp=memchr(p,'&',(size_t)(e-p));
                size_t len=amp?(size_t)(amp-p):(size_t)(e-p);
                if(len>=2 && p[0]=='p' && p[1]=='=') decodificar(poema,p+2,len-2);
                else if(len>=2 && p[0]=='t' && p[1]=='='){ char tmp[16]; size_t l=len-2; if(l>15) l=15; memcpy(tmp,p+2,l); tmp[l]=0; tick=atoi(tmp); }
                else if(len>=2 && p[0]=='w' && p[1]=='='){ char tmp[16]; size_t l=len-2; if(l>15) l=15; memcpy(tmp,p+2,l); tmp[l]=0; an=atoi(tmp); }
                else if(len>=2 && p[0]=='h' && p[1]=='='){ char tmp[16]; size_t l=len-2; if(l>15) l=15; memcpy(tmp,p+2,l); tmp[l]=0; al=atoi(tmp); }
                else if(len>=2 && p[0]=='r' && p[1]=='='){ char tmp[16]; size_t l=len-2; if(l>15) l=15; memcpy(tmp,p+2,l); tmp[l]=0; sem=(unsigned int)strtoul(tmp,NULL,10); }
                if(!amp) break;
                p=amp+1;
              } }
            if(tick<0) tick=0;
            if(an<128||an>1600) an=768;
            if(al<96||al>1200) al=512;
            { int palabras;
              if(strcmp(poema,poema_cache)!=0 || an!=can || al!=cal || sem!=csem || ir_n<=0){
                  ir_n=obra_ir_desde_texto(poema,ir_cache,sizeof(ir_cache));
                  strncpy(poema_cache,poema,sizeof(poema_cache)-1); poema_cache[sizeof(poema_cache)-1]=0;
                  can=an; cal=al; csem=sem;
              }
              if(ir_n>0) palabras=obra_generar_desde_ir(ir_cache,(size_t)ir_n,"/tmp/prosodia_vivo.ppm",tick,an,al,sem);
              else palabras=obra_generar_desde_texto_tick_tamano_semilla(poema,"/tmp/prosodia_vivo.ppm",tick,an,al,sem);
              { size_t l=0; u8 *ppm=leer_archivo("/tmp/prosodia_vivo.ppm",&l); char h[220]; int hl;
                if(ppm){ hl=snprintf(h,sizeof(h),"HTTP/1.1 200 OK\r\nContent-Type: image/x-portable-pixmap\r\nContent-Length: %zu\r\nX-Prosodia-Palabras: %d\r\nX-Prosodia-Tick: %d\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n",l,palabras,tick); enviar_todo(c,h,(size_t)hl); enviar_todo(c,ppm,l); free(ppm); }
                else { const char *err="HTTP/1.1 500 ERR\r\nConnection: close\r\n\r\n"; enviar_todo(c,err,strlen(err)); }
              }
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
    int i, an=768, al=512, azar=0; unsigned int semilla=0;
    if (argc < 2) {
        fprintf(stderr, "Uso: prosodia <ejecutar|compilar|analizar|vivo|version> poema.prs [-o salida] [-s 768x512] [-r semilla] [-a]\n");
        return 1;
    }
    if (strcmp(argv[1], "version") == 0) {
        printf("Prosodia 0.1\n");
        return 0;
    }
    for (i = 2; i < argc; i++) {
        if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) salida = argv[++i];
        else if (strcmp(argv[i], "-s") == 0 && i + 1 < argc) { if(sscanf(argv[++i], "%dx%d", &an, &al) != 2){ fprintf(stderr, "Tamano invalido\n"); return 1; } }
        else if (strcmp(argv[i], "-r") == 0 && i + 1 < argc) semilla = (unsigned int)strtoul(argv[++i], NULL, 10);
        else if (strcmp(argv[i], "-a") == 0 || strcmp(argv[i], "--azar") == 0) azar = 1;
        else if (strcmp(argv[i], "--ops") == 0) { }
        else if (!entrada) entrada = argv[i];
    }
    if (strcmp(argv[1], "ejecutar") == 0) {
        if (!entrada) { fprintf(stderr, "Falta entrada\n"); return 1; }
        return ejecutar_programa(entrada, salida, an, al, semilla, azar);
    }
    if (strcmp(argv[1], "compilar") == 0 || strcmp(argv[1], "empaquetar") == 0) {
        if (!entrada) { fprintf(stderr, "Falta entrada\n"); return 1; }
        if (strcmp(argv[1], "compilar") == 0 && argc < 4) salida = "obra";
        if (strcmp(argv[1], "empaquetar") == 0 && !salida) salida = "obra";
        return compilar_a_archivo(entrada, salida);
    }
    if (strcmp(argv[1], "analizar") == 0) {
        int ops=0;
        if (!entrada) { fprintf(stderr, "Falta entrada\n"); return 1; }
        for(int j=2;j<argc;j++) if(strcmp(argv[j],"--ops")==0) ops=1;
        return analizar_poema(entrada, ops);
    }
    if (strcmp(argv[1], "vivo") == 0) {
        servir_vivo();
        return 0;
    }
    fprintf(stderr, "Orden desconocida: %s\n", argv[1]);
    return 1;
}
