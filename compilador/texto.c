#include <string.h>
#include "texto.h"
int prosodia_es_letra(unsigned char c){ return (c>='A'&&c<='Z')||(c>='a'&&c<='z')||c>=0x80; }
void prosodia_copiar_palabra(const char *s,size_t n,char *out,size_t cap){
    size_t i,j=0;
    for(i=0;i<n&&j+1<cap;i++){
        unsigned char c=(unsigned char)s[i];
        if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||c>=0xC0||(c>=0x80&&c<=0xBF)){
            if(c>='A'&&c<='Z') c=(unsigned char)(c-'A'+'a');
            out[j++]=(char)c;
        }
    }
    out[j]=0;
}

int prosodia_parece_espanol(const char *s){
    size_t n,i; int tiene_noascii=0;
    for(i=0;s[i];i++){ unsigned char c=(unsigned char)s[i]; if(c>=0x80){ tiene_noascii=1; break; } }
    if(tiene_noascii) return 1;
    n=strlen(s);
    if(n==0) return 0;
    {
        static const char *en[]={"the","and","you","your","with","that","this","from","have","are","was","were","been","not","but","what","all","can","had","her","his","one","our","out","for","she","they","them","their","there","then","when","who","will","would","into","about","just","like","more","some","than","very","over","also","after","back","only","know","time","could","make","made","want","give","even","most","much","many","well","hello","world","love","dark","light","night","dream","life","death","soul","heart","eyes","fire","water","sky","wind","rain","blood","moon","sun","star","black","white","blue","red","green","it","its","my","we","us","do","did","does","be","if","or","an","as","at","by","up","so","on","in","to","of","he","i","me","is","am","english","spanish",0};
        for(int k=0;en[k];k++) if(strcmp(s,en[k])==0) return 0;
        { const char *esuf[]={"ing","tion","ness","ment","ful","less","ous","ish","ght","ould","lly","ked","ted","red","hed","wed",0};
          for(int k=0;esuf[k];k++){ size_t m=strlen(esuf[k]); if(n>m+2 && strcmp(s+n-m,esuf[k])==0) return 0; } }
    }
    {
        static const char *comunes[]={"el","la","los","las","un","una","de","del","al","y","o","en","es","se","me","te","mi","su","sus","con","por","para","ante","sin","muy","mas","no","si","ya","que","como","pero","porque","cuando","donde","quien","cual","este","esta","esto","estos","estas","ese","esa","esos","esas","a","e","u","lo","le","les","nos","tu","yo","son","fue","ser","hay","tan","todo","toda","todos","todas","otro","otra","otros","otras","entre","sobre","desde","hacia","hasta","tambien","aqui","alli","ahora","bien","mal","nuevo","nueva","nuevos","nuevas",0};
        for(int k=0;comunes[k];k++) if(strcmp(s,comunes[k])==0) return 1;
    }
    {
        const char *suf[]={"ar","er","ir","ando","iendo","yendo","ado","ada","idos","idas","amos","emos","imos","aban","aste","iste","mente","cion","sion","dad","tad","oso","osa","ables","ibles","ismo","ista","es","as","os",0};
        for(int k=0;suf[k];k++){ size_t m=strlen(suf[k]); if(n>m+1 && strcmp(s+n-m,suf[k])==0) return 1; }
    }
    if(n>2){ char c=s[n-1]; if(c=='a'||c=='o'||c=='e') return 1; }
    return 0;
}