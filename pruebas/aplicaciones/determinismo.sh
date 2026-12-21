#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
./prosodia ejecutar ejemplos/poema.prs -o /tmp/prosodia_d1.ppm -r 7
./prosodia ejecutar ejemplos/poema.prs -o /tmp/prosodia_d2.ppm -r 7
cmp -s /tmp/prosodia_d1.ppm /tmp/prosodia_d2.ppm || { echo "misma semilla difiere" >&2; exit 1; }
./prosodia ejecutar ejemplos/poema.prs -o /tmp/prosodia_t1.ppm -r 7
./prosodia ejecutar ejemplos/poema.prs -o /tmp/prosodia_t2.ppm -r 8
if cmp -s /tmp/prosodia_t1.ppm /tmp/prosodia_t2.ppm; then echo "semillas distintas dan igual" >&2; exit 1; fi
rm -f /tmp/prosodia_d1.ppm /tmp/prosodia_d2.ppm /tmp/prosodia_t1.ppm /tmp/prosodia_t2.ppm