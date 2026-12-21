#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
./prosodia compilar ejemplos/poema.prs -o /tmp/prosodia_poema
chmod +x /tmp/prosodia_poema
rm -f /tmp/prosodia_poema.ppm
/tmp/prosodia_poema -o /tmp/prosodia_poema.ppm
test -s /tmp/prosodia_poema.ppm
grep -q "P6" /tmp/prosodia_poema.ppm
