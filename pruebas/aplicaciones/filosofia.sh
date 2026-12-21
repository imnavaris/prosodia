#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
./prosodia ejecutar ejemplos/poema.prs -o /tmp/f1.ppm
./prosodia ejecutar ejemplos/poema.prs -o /tmp/f2.ppm
cmp -s /tmp/f1.ppm /tmp/f2.ppm
./prosodia ejecutar ejemplos/poema.prs -o /tmp/a1.ppm -a
./prosodia ejecutar ejemplos/poema.prs -o /tmp/a2.ppm -a
if cmp -s /tmp/a1.ppm /tmp/a2.ppm; then echo "azar igual" >&2; exit 1; fi
! grep -q 'luna(' compilador/obra.c
! grep -q 'estrella(' compilador/obra.c
rm -f /tmp/f1.ppm /tmp/f2.ppm /tmp/a1.ppm /tmp/a2.ppm
