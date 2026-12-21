#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
./prosodia ejecutar ejemplos/poema.prs -o /tmp/prosodia_tick_a.ppm
./prosodia ejecutar ejemplos/poema.prs -o /tmp/prosodia_tick_b.ppm
test -s /tmp/prosodia_tick_a.ppm
test -s /tmp/prosodia_tick_b.ppm
./prosodia ejecutar ejemplos/poema.prs -o /tmp/prosodia_chica.ppm -s 320x200
grep -q "P6" /tmp/prosodia_chica.ppm
./prosodia ejecutar ejemplos/poema.prs -o /tmp/prosodia_png.png -s 320x200
test -s /tmp/prosodia_png.png
sig=$(od -An -tx1 -N8 /tmp/prosodia_png.png | tr -d ' \n')
[ "$sig" = "89504e470d0a1a0a" ]
if ./prosodia ejecutar no_existe.prs -o /tmp/prosodia_no.ppm 2>/dev/null; then exit 1; fi
rm -f /tmp/prosodia_tick_a.ppm /tmp/prosodia_tick_b.ppm /tmp/prosodia_chica.ppm /tmp/prosodia_png.png
