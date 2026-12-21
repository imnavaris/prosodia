#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
./probar
binarios/verificar_lexico lengua/base.tsv lengua/mar.tsv
if grep -rnE '\b(byte|bytes|op|ops)\b' ejemplos pruebas --include='*.prs'; then
  echo 'VER_ERR vocabulario ajeno en poema' >&2
  exit 1
fi
