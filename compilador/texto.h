#ifndef PROSODIA_TEXTO_H
#define PROSODIA_TEXTO_H
#include <stddef.h>
void prosodia_copiar_palabra(const char *s,size_t n,char *out,size_t cap);
int prosodia_es_letra(unsigned char c);
int prosodia_parece_espanol(const char *s);
#endif
