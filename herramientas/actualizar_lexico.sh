#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p diccionarios .tmp-lexico
gcc -std=c11 -O2 -Wall -Wextra -Werror herramientas/compilar_lexico.c -o .tmp-lexico/compilar_lexico
gcc -std=c11 -O2 -Wall -Wextra -Werror herramientas/extraer_frases.c -o .tmp-lexico/extraer_frases
if [ ! -s .tmp-lexico/forms-table.txt.gz ]; then
  curl -fsSL --max-time 120 -o .tmp-lexico/forms-table.txt.gz \
    https://raw.githubusercontent.com/SpanishForge/phrases-data/main/forms-table/forms-table.txt.gz
fi
esperado=81828c3f74d0483fe1595432c5a002925462d5e3fa74a7b6d390d9a2520aca07
obtenido=$(sha256sum .tmp-lexico/forms-table.txt.gz | cut -d' ' -f1)
if [ "$obtenido" != "$esperado" ]; then
  echo "El dataset descargado cambió; verificá la fuente antes de compilar el léxico." >&2
  exit 1
fi
if [ ! -s .tmp-lexico/phrases.json.zip ]; then
  curl -fsSL --max-time 120 -o .tmp-lexico/phrases.json.zip \
    https://raw.githubusercontent.com/SpanishForge/phrases-data/main/releases/phrases.json.zip
fi
esperado_frases=437bf8433fb27ff047e6591441d97185a83952cefb996605fd902a66b2479bf2
obtenido_frases=$(sha256sum .tmp-lexico/phrases.json.zip | cut -d' ' -f1)
if [ "$obtenido_frases" != "$esperado_frases" ]; then
  echo "El dataset de frases cambió; verificá la fuente antes de compilar el léxico." >&2
  exit 1
fi
unzip -p .tmp-lexico/phrases.json.zip phrases.json | .tmp-lexico/extraer_frases > .tmp-lexico/extras.tsv
if [ ! -s .tmp-lexico/extras.tsv ]; then
  echo "No se pudieron extraer las palabras funcionales de phrases.json.zip." >&2
  exit 1
fi
gzip -dc .tmp-lexico/forms-table.txt.gz | .tmp-lexico/compilar_lexico diccionarios/lexico.bin .tmp-lexico/extras.tsv
rm -f .tmp-lexico/compilar_lexico .tmp-lexico/extraer_frases .tmp-lexico/forms-table.txt.gz .tmp-lexico/phrases.json.zip .tmp-lexico/extras.tsv
rmdir .tmp-lexico 2>/dev/null || true
