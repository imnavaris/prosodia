#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
salida=$(printf '7 + 5\n9 / 0\n20 - 3\n6 * 7\n' | ./prosodia ejecutar ejemplos/calculadora.prs)
esperado=$(printf '12\n0\n17\n42')
[ "$salida" = "$esperado" ] || { echo "FALLÓ calculadora: $salida" >&2; exit 1; }
