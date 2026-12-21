#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
./construir
./prosodia compilar compilador/fuente.prs -o binarios/etapa1
binarios/etapa1 < compilador/fuente.prs > /tmp/prosodia-etapa2
chmod +x /tmp/prosodia-etapa2
/tmp/prosodia-etapa2 < compilador/fuente.prs > /tmp/prosodia-etapa3
cmp /tmp/prosodia-etapa2 /tmp/prosodia-etapa3
