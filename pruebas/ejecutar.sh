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

[ "$(./prosodia version)" = 'Prosodia 0.1' ]

./prosodia analizar ejemplos/poema.prs | grep -q 'POEMA'

./pruebas/aplicaciones/obra.sh
./pruebas/aplicaciones/compilar_obra.sh
./pruebas/aplicaciones/estado.sh
./pruebas/aplicaciones/tick.sh
./pruebas/aplicaciones/semantica_visual.sh
./pruebas/aplicaciones/filosofia.sh
./pruebas/aplicaciones/ingles.sh
./pruebas/aplicaciones/composicion.sh
./pruebas/aplicaciones/morfologia.sh
./pruebas/aplicaciones/determinismo.sh
./pruebas/aplicaciones/png.sh
./pruebas/aplicaciones/cache.sh

./prosodia ejecutar ejemplos/poema.prs -o /tmp/prosodia-det-$$.ppm
test -s /tmp/prosodia-det-$$.ppm
rm -f /tmp/prosodia-det-$$.ppm
