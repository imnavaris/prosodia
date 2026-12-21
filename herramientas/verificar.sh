#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
./probar
if grep -rnE '[0-9]' ejemplos --include='*.prs'; then
  echo 'VER_ERR cifras en poema' >&2
  exit 1
fi
if grep -rnE '[+*/=<>-]' ejemplos --include='*.prs'; then
  echo 'VER_ERR signos en poema' >&2
  exit 1
fi
