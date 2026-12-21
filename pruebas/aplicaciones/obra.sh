#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
rm -f /tmp/prosodia_obra.ppm
./prosodia ejecutar ejemplos/poema.prs -o /tmp/prosodia_obra.ppm
test -s /tmp/prosodia_obra.ppm
grep -q "P6" /tmp/prosodia_obra.ppm
