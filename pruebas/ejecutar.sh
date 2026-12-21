#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
./construir
por_semilla() {
  fuente="$1"
  esperado="$2"
  bin="/tmp/prosodia-semilla-$$"
  salida="/tmp/prosodia-salida-$$"
  binarios/prosodia_semilla < "$fuente" > "$bin"
  chmod +x "$bin"
  "$bin" > "$salida"
  rm -f "$bin"
  if ! cmp -s "$salida" "$esperado"; then
    echo "FALLÓ $fuente" >&2
    rm -f "$salida"
    exit 1
  fi
  rm -f "$salida"
}
printf '42' > /tmp/prosodia-esperado-$$
por_semilla pruebas/semilla/suma.prs /tmp/prosodia-esperado-$$
printf '55' > /tmp/prosodia-esperado-$$
por_semilla pruebas/semilla/bucle.prs /tmp/prosodia-esperado-$$
rm -f /tmp/prosodia-esperado-$$

binarios/verificar_lexico lengua/base.tsv lengua/mar.tsv

[ "$(./prosodia version)" = 'Prosodia 0.1' ]

./prosodia analizar pruebas/gramatica/vacio.prs | grep -qx 'PROGRAMA 0 0'
./prosodia analizar pruebas/gramatica/utf8.prs | grep -q 'NODO NOMINAL'
./prosodia analizar pruebas/gramatica/raro.prs | grep -q 'NODO CONECTOR'

./pruebas/aplicaciones/calculadora.sh
./pruebas/aplicaciones/ascii.sh

[ "$(./prosodia ejecutar pruebas/semantica/cero.prs)" = '0' ]
[ "$(./prosodia ejecutar pruebas/semantica/rango.prs)" = '0
0' ]
timeout 5 ./prosodia ejecutar pruebas/semantica/recursion.prs

[ "$(./prosodia ejecutar pruebas/lenguaje/definiciones.prs)" = '4
4' ]
[ "$(./prosodia ejecutar pruebas/lenguaje/poesia.prs)" = '5
3' ]

./prosodia compilar ejemplos/calculadora.prs -o /tmp/prosodia-det-a-$$
./prosodia compilar ejemplos/calculadora.prs -o /tmp/prosodia-det-b-$$
cmp /tmp/prosodia-det-a-$$ /tmp/prosodia-det-b-$$
rm -f /tmp/prosodia-det-a-$$ /tmp/prosodia-det-b-$$
