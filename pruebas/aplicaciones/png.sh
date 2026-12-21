#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
./prosodia ejecutar ejemplos/poema.prs -o /tmp/prosodia_may.PNG
sig=$(od -An -tx1 -N8 /tmp/prosodia_may.PNG | tr -d ' \n')
[ "$sig" = "89504e470d0a1a0a" ] || { echo "PNG invalido" >&2; exit 1; }
rm -f /tmp/prosodia_may.PNG