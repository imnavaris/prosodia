# Prosodia · núcleo de arranque, léxico masivo y runtime autónomo

Entrega para Linux x86-64, sin Python. Conserva el compilador autohospedado de los 63 versos canónicos de `nucleo/` y agrega un intérprete poético con léxico masivo, motor determinista, ejecutables autónomos y ventana/audio/juego con SDL2.

## Uso

    ./prosodia verificar ejemplos/torre.prs
    ./prosodia analizar ejemplos/torre.prs
    ./prosodia ejecutar ejemplos/torre.prs --salida salida
    ./prosodia determinismo ejemplos/torre.prs --corridas 10
    ./prosodia medir ejemplos/torre.prs
    ./prosodia huella ejemplos/torre.prs
    ./prosodia compilar ejemplos/torre.prs --salida ./torre_auto
    ./torre_auto --offline salida_auto
    ./torre_auto --ventana
    ./torre_auto --juego
    ./torre_auto --juego-prueba
    ./prosodia --version
    ./herramientas/verificar.sh
    ./prosodia poema programa.c --salida poema.prs
    ./prosodia verificar ejemplos/ronda.prs
    ./prosodia compilar ejemplos/ronda.prs --destino nativo --salida ./ronda
    ./prosodia compilar ejemplos/ronda.prs --destino wasm --salida ./ronda.wasm
    ./prosodia vocabulario

Un poema libre se verifica, se analiza y se ejecuta sin errores. La consola produce cuadros PPM de 192×108, un `sonido.wav` PCM mono a 44.1 kHz y los SHA-256 del plan, los cuadros y el audio. No hay palabras reservadas ni sintaxis de C en el poema; cualquier texto español se acepta y las palabras desconocidas reciben una interpretación determinista.

`compilar` sobre un poema libre genera por defecto un ELF autónomo que lleva el plan embebido al final de sí mismo. No necesita el repositorio ni archivos externos. `--destino mundo` escribe la partitura de texto y `--destino wasm` sigue reservado al núcleo canónico. El ejecutable autónomo acepta `--offline carpeta`, `--ventana`, `--juego`, `--juego-prueba`, `--ventana-prueba`, `--juego-ventana-prueba` y `--version`; cualquier opción desconocida falla con código 2 sin abrir ventana. La ventana usa SDL2 y el audio usa el dispositivo SDL en bucle; si no hay display, el modo por defecto escribe la escena en `salida`. El juego mueve un orbe con flechas/WASD, recoge las entidades del poema, muestra progreso y marca victoria al completar todas; Espacio reinicia y Esc cierra. `PROSODIA_REPRODUCTOR` permite empaquetar otro binario runtime para pruebas o distribución.

## Léxico

`diccionarios/lexico.bin` contiene 558.081 formas plegadas derivadas de SpanishForge `forms-table`: 601.129 formas flexionadas y 51.518 lemas de español, clasificados en verbo, sustantivo y adjetivo. El archivo usa mmap y una tabla hash embebida: la carga y el análisis ya no recorren listas ni reconstruyen la tabla en cada ejecución. La atribución y las licencias CC BY-SA 4.0 / ODbL 1.0 están en `diccionarios/LEEME.md`. Para regenerarlo: `./herramientas/actualizar_lexico.sh`.

El formato binario es `LEX2`: cabecera, tabla hash abierta y registros variables. `consola/lengua.c` conserva silabeo, lematización y clasificación; ya no hay pesos, sinergias ni diccionarios TOML de 1.500 lemas.

## Motor y capa Prosodia

`consola/mundo.c` separa versos y estrofas, reconoce entidades, acciones, adjetivos, adverbios, números, negaciones y causalidad. `consola/escena.c` evalúa las reglas y dibuja formas, partículas, ondas y brillos; sintetiza el audio y expone `escena_cuadro` y `escena_audio` para el reproductor.

`nucleo/interprete/plan.prs` es un intérprete de plan escrito en Prosodia y compilado por `binarios/prosodiac_etapa2`. Lee un guion de bytes desde entrada estándar, ejecuta acumulación, duplicación, reinicio y salida de enteros de 64 bits, y escribe el resultado. `prosodia huella` traduce el plan semántico de un poema a ese guion y lo ejecuta en el intérprete Prosodia. El análisis léxico y el renderizado de píxeles/audio siguen en C11: la portabilidad total del analizador a Prosodia requiere ampliar el lenguaje canónico con archivos, punto flotante y bibliotecas de ventana.

## Núcleo canónico y verificación

`binarios/nucleo.prs` compila con la etapa cero y se autocompila byte a byte igual en etapa uno y dos. `probar` verifica 558.081 formas léxicas, poemas libres con imagen/sonido/determinismo, entradas UTF-8 inválidas y poemas largos, corrupción de planes, importación literaria desde C, ejecutable autónomo fuera del repositorio, rechazo de opciones desconocidas y planes alterados, ventana SDL en modo prueba, juego determinista, intérprete Prosodia, 100 casos válidos, 100 inválidos, diez traducciones por fuente contra los hashes ELF, 10.000 mutaciones diferenciales y WASM canónico. `herramientas/verificar.sh` repite build, pruebas, autónomo, ventana/juego y ejecuta los binarios bajo AddressSanitizer y UndefinedBehaviorSanitizer.

    ./construir
    ./probar
    ./herramientas/verificar.sh

Requiere GCC, GNU binutils, coreutils, sh compatible, libSDL2 y pkg-config para la ventana/audio. `pruebas/resultados.txt` guarda una ejecución real. No se ejecuta el código producido por mutaciones; la ausencia de fallos observados no demuestra ausencia de accesos inválidos. El archivo `diccionarios/lexico.bin` debe estar presente o regenerarse con `herramientas/actualizar_lexico.sh`. No hay editor en vivo ni reproducción de audio fuera de SDL.
