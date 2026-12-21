#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
salida=$(printf '4\n' | ./prosodia ejecutar ejemplos/ascii.prs)
esperado=$(printf '   *\n  ***\n *****\n*******\n *****\n  ***\n   *')
[ "$salida" = "$esperado" ] || { echo "FALLÓ ascii: $salida" >&2; exit 1; }
