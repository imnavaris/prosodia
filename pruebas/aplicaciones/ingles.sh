#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
printf 'hello world this is not spanish\n' > /tmp/prosodia_en.prs
out=$(./prosodia ejecutar /tmp/prosodia_en.prs -o /tmp/prosodia_en.ppm 2>&1)
echo "$out" | grep -q "0 palabras activas"
printf 'hola mundo luz\n' > /tmp/prosodia_es.prs
out2=$(./prosodia ejecutar /tmp/prosodia_es.prs -o /tmp/prosodia_es.ppm 2>&1)
echo "$out2" | grep -q "palabras activas"
! echo "$out2" | grep -q "0 palabras activas"
rm -f /tmp/prosodia_en.prs /tmp/prosodia_en.ppm /tmp/prosodia_es.prs /tmp/prosodia_es.ppm
