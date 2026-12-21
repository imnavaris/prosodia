#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p diccionarios .tmp-lexico
gcc -std=c11 -O2 -Wall -Wextra -Werror herramientas/compilar_lexico.c -o .tmp-lexico/compilar_lexico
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
gzip -dc .tmp-lexico/forms-table.txt.gz | .tmp-lexico/compilar_lexico diccionarios/lexico.bin
rm -f .tmp-lexico/compilar_lexico .tmp-lexico/forms-table.txt.gz
rmdir .tmp-lexico 2>/dev/null || true
