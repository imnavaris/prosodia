#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
export LC_ALL=C
raiz=$(pwd)
tmp=$(mktemp -d /tmp/prosodia-verificar.XXXXXX)
asan_pid=""
asan_probar=""
asan_repro=""
asan_vivo=""
limpiar() {
  [ -n "$asan_pid" ] && rm -f "$asan_pid"
  [ -n "$asan_probar" ] && rm -f "$asan_probar"
  [ -n "$asan_repro" ] && rm -f "$asan_repro"
  [ -n "$asan_vivo" ] && rm -f "$asan_vivo"
  rm -rf -- "${tmp:?}"
}
trap limpiar EXIT
trap 'limpiar; exit 130' INT TERM
printf '== construcción ==\n'
./construir
printf '== pruebas ==\n'
./probar
printf '== version y ayuda ==\n'
./prosodia --version
./prosodia ayuda >/dev/null
printf '== poemas y determinismo ==\n'
for f in ejemplos/torre.prs ejemplos/sinte.prs ejemplos/marea.prs ejemplos/pasillo.prs ejemplos/escultura.prs ejemplos/web.prs; do
  ./prosodia determinismo "$f" --corridas 3 >/dev/null
done
./prosodia huella ejemplos/torre.prs >/dev/null
printf '== vivo y compilar --ver ==\n'
./prosodia vivo --prueba ejemplos/torre.prs >/dev/null
printf 'La torre se desvaneció pudriéndose hasta el infinito.\nAhí fue el mar el culpable.\n' | ./prosodia vivo --prueba >/dev/null
if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2; then
  SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy DISPLAY=:0 ./prosodia vivo ejemplos/torre.prs --auto-cierre 250
  SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy DISPLAY=:0 ./prosodia gui --auto-cierre 250
fi
(cd "$tmp" && env -u DISPLAY -u WAYLAND_DISPLAY "$raiz/prosodia" compilar "$raiz/ejemplos/torre.prs" --salida "$tmp/torre-ver" --ver >/dev/null)
test -s "$tmp/salida/escena/cuadro_000.ppm"
test -s "$tmp/salida/escena/sonido.wav"
printf '== ejecutable autónomo ==\n'
./prosodia compilar ejemplos/torre.prs --salida "$tmp/torre"
"$tmp/torre" --version >/dev/null
"$tmp/torre" --juego-prueba >/dev/null
"$tmp/torre" --offline "$tmp/escena" >/dev/null
test -s "$tmp/escena/escena/cuadro_000.ppm"
test -s "$tmp/escena/escena/sonido.wav"
if "$tmp/torre" --ver >/dev/null 2>&1; then
  echo 'La opción desconocida debió fallar.' >&2
  exit 1
fi
if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2; then
  SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$tmp/torre" --ventana-prueba
  SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$tmp/torre" --juego-ventana-prueba
fi
printf '== sanitizers ==\n'
asan_pid=.prosodia-asan-$$
asan_probar=.probar-asan-$$
asan_repro=.reproductor-asan-$$
asan_vivo=.vivo-asan-$$
gcc -std=c11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE \
  consola/prosodia.c consola/funciones.c consola/lengua.c consola/mundo.c consola/escena.c consola/importar.c -o "$asan_pid" -lm
gcc -std=c11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE \
  consola/vivo.c consola/mundo.c consola/lengua.c consola/escena.c consola/funciones.c -o "$asan_vivo" -lm
gcc -std=c11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE \
  pruebas/probar.c pruebas/mutaciones/difusor.c consola/funciones.c consola/lengua.c consola/mundo.c consola/escena.c consola/importar.c -o "$asan_probar" -lm
if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2; then
  gcc -std=c11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -DUSAR_SDL=1 \
    $(pkg-config --cflags sdl2) consola/reproductor.c consola/mundo.c consola/lengua.c consola/escena.c consola/funciones.c \
    -o "$asan_repro" -lm $(pkg-config --libs sdl2)
else
  gcc -std=c11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE \
    consola/reproductor.c consola/mundo.c consola/lengua.c consola/escena.c consola/funciones.c -o "$asan_repro" -lm
fi
ASAN_OPTIONS=detect_leaks=1 "./$asan_pid" ejecutar ejemplos/torre.prs --salida "$tmp/asan-escena" >/dev/null
ASAN_OPTIONS=detect_leaks=1 "./$asan_pid" determinismo ejemplos/sinte.prs --corridas 2 >/dev/null
ASAN_OPTIONS=detect_leaks=1 "./$asan_pid" huella ejemplos/torre.prs >/dev/null
PROSODIA_REPRODUCTOR="./$asan_repro" ASAN_OPTIONS=detect_leaks=1 "./$asan_pid" compilar ejemplos/torre.prs --salida "$tmp/torre-asan"
ASAN_OPTIONS=detect_leaks=1 "$tmp/torre-asan" --offline "$tmp/asan-auto" >/dev/null
ASAN_OPTIONS=detect_leaks=1 "$tmp/torre-asan" --juego-prueba >/dev/null
PROSODIA_MUTACIONES=200 ASAN_OPTIONS=detect_leaks=1 "./$asan_probar" > "$tmp/probar-asan.log" 2>&1
PROSODIA_RAIZ=. ASAN_OPTIONS=detect_leaks=1 "./$asan_vivo" --prueba ejemplos/torre.prs >/dev/null
printf 'Producción verificada: build, pruebas, autónomo, vivo, ventana/juego y sanitizers.\n'
