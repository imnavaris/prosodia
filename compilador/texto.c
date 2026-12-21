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
