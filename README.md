# Prosodia

Prosodia es un proyecto experimental que convierte poemas escritos en español natural en escenas audiovisuales deterministas. No se escribe código: se escribe poesía. El programa lee un poema, interpreta sus palabras, relaciones y acciones, y produce una animación con sonido que siempre es la misma para el mismo texto.

El repositorio también conserva un pequeño compilador autohospedado de 63 versos, usado como núcleo de arranque y como banco de pruebas de determinismo. El intérprete poético, el léxico masivo y el runtime autónomo son la parte pensada para usar desde la consola.

## Qué se puede hacer

- Leer un poema libre en español y analizar qué entidades, acciones y relaciones detecta. Las líneas muy largas se dividen en versos por puntuación.
- Ejecutarlo para obtener cuadros de imagen y un archivo de audio.
- Editarlo en vivo con `prosodia vivo`: con SDL2 abre una GUI con editor y resultado en dos paneles; sin entorno gráfico usa consola y recarga de archivo.
- Verificar que dos ejecuciones producen exactamente el mismo resultado.
- Compilar el poema a un ejecutable autónomo que lleva su plan incorporado, y lanzarlo al terminar con `--ver` o `--juego`.
- Abrir una ventana con la animación, reproducir el sonido o jugar una escena interactiva.
- Leer un archivo C y devolver un poema literario en español inspirado en sus rasgos, sin mostrar identificadores ni signos de programación.
- Consultar y regenerar el léxico masivo usado para reconocer palabras españolas.

## Requisitos

- Linux x86-64.
- GCC, GNU binutils, coreutils y un intérprete de órdenes compatible con `sh`.
- `libsdl2` y `pkg-config` para la ventana, el audio y el juego. Sin SDL2 el proyecto se compila igual y funciona en modo offline.
- `unzip` solo para regenerar el léxico desde los datos de SpanishForge.

No se usa Python en ninguna parte del proyecto.

## Inicio rápido

Desde la raíz del repositorio:

```sh
./construir
./probar
```

`./construir` compila el núcleo autohospedado, el ejecutable `prosodia`, el reproductor y las herramientas. `./probar` ejecuta la batería de pruebas.

Para analizar y ejecutar un poema de ejemplo:

```sh
./prosodia verificar ejemplos/torre.prs
./prosodia analizar ejemplos/torre.prs
./prosodia ejecutar ejemplos/torre.prs --salida salida
```

El resultado queda en `salida/torre/`: una secuencia de imágenes PPM de 192×108 y un archivo `sonido.wav` con dos segundos de audio mono a 44.1 kHz. La consola imprime además tres huellas SHA-256: una del plan semántico, una de los cuadros y una del audio.

El poema de ejemplo es:

```text
La torre se desvaneció pudriéndose hasta el infinito.
Ahí fue el mar el culpable.
```

Prosodia detecta una torre que se desvanece, un mar que ondula y una relación de causalidad entre ambos. Las palabras desconocidas no hacen fallar el programa y no generan nada: se ignoran sin producir entidades, acciones, imagen ni sonido.

## Ejecutable autónomo

Un poema se puede convertir en un programa independiente:

```sh
./prosodia compilar ejemplos/torre.prs --salida ./torre_auto
./torre_auto --offline salida_auto
./torre_auto --ventana
./torre_auto --juego
```

Para compilar y ver el resultado en el mismo paso:

```sh
./prosodia compilar ejemplos/torre.prs --salida ./torre_auto --ver
./prosodia compilar ejemplos/torre.prs --salida ./torre_auto --juego
```

Con `--ver`, después de compilar se ejecuta el binario. Si hay entorno gráfico abre la ventana y reproduce el audio; si no, escribe la escena offline en `salida/`. Con `--juego` abre directamente el modo interactivo.

## Live coding con `prosodia vivo`

```sh
./prosodia vivo ejemplos/torre.prs
./prosodia gui
```

Con SDL2 y entorno gráfico, `prosodia vivo` abre un entorno de live coding con dos paneles dentro de la misma ventana:

- Panel izquierdo: editor del poema en Prosodia. Se escribe directamente en español, con tildes, eñes y signos de puntuación. No tiene textos ni ayudas permanentes: solo el poema y el cursor.
- Panel derecho: resultado en vivo ocupando todo el panel. Al presionar Enter se compila el poema y se muestra la escena animada; el audio se actualiza y se reproduce en bucle generativo.
- Barra inferior: solo estadísticas de compilación (versos, entidades, acciones y milisegundos). En la esquina inferior derecha hay un botón `?`; recién al apretarlo aparece la ayuda con los atajos. También responde a `?` o `F1`.

Atajos del editor (dentro de la ayuda del botón `?`):

| Tecla | Efecto |
| --- | --- |
| `Enter` | Agrega un verso nuevo y compila el poema. |
| `Backspace` | Borra el último carácter y recompila. |
| `Tab` | Inserta dos espacios. |
| `Ctrl+L` | Limpia el poema. |
| `Ctrl+V` | Pega texto del portapapeles. |
| `Ctrl+S` | Guarda en el archivo indicado al abrir `prosodia vivo archivo.prs`. |
| `Esc` | Cierra la ayuda o el entorno. |

Las palabras que no existen en el léxico no generan nada: ni entidades, ni acciones, ni imagen, ni sonido. Si el poema no tiene palabras conocidas, el panel queda vacío y el audio en silencio.

El motor visual y sonoro es generativo y continuo: no usa figuras predeterminadas por palabra. Cada palabra conocida aporta genes derivados de su forma (color, tamaño, brillo, velocidad, caos, armonía, movimiento) y el poema se compone con primitivas paramétricas continuas y síntesis de audio evolutiva. Los modificadores fijos (colores, tamaños, intensidad, velocidad, estatismo, etc.) ajustan esos parámetros, y las sinergias entre entidades y acciones producen el resultado emergente. En la GUI el tiempo visual y el audio avanzan de forma continua, sin repetir un bucle cerrado.

El análisis y la actualización de escena toman milisegundos, muy por debajo de un segundo. Para archivos sin entorno gráfico, `prosodia vivo archivo.prs` mantiene el modo consola con recarga automática al guardar cambios, y escribe la escena en `salida/vivo/` (o en la carpeta indicada con `--salida`).

También se puede escribir el poema directamente en la terminal sin entorno gráfico:

```sh
./prosodia vivo
```

Cada línea que escribís y enviás con Enter se agrega al poema y actualiza la escena. Comandos disponibles:

| Comando | Efecto |
| --- | --- |
| `.limpiar` | Vacía el poema actual. |
| `.atras` | Quita el último verso. |
| `.guardar ruta.prs` | Guarda el poema actual. |
| `.recargar` | Fuerza la recarga del archivo en modo archivo. |
| `.salir` o `:q` | Cierra el intérprete vivo. |

Para probar el análisis sin abrir ventana ni entrar en bucle:

```sh
./prosodia vivo --prueba ejemplos/torre.prs
```

El archivo `torre_auto` contiene el plan del poema y el reproductor. Se puede copiar fuera del repositorio y ejecutar sin depender de la carpeta original.

Opciones del ejecutable autónomo:

| Opción | Efecto |
| --- | --- |
| `--offline carpeta` | Escribe cuadros PPM y `sonido.wav` en la carpeta indicada. |
| `--ventana` | Abre una ventana SDL2 con la animación y reproduce el audio en bucle. |
| `--juego` | Abre el modo interactivo: mover un orbe con flechas o WASD, recoger las entidades del poema y completar el progreso. |
| `--juego-prueba` | Ejecuta el juego sin ventana y deja una huella verificable. |
| `--ventana-prueba` | Abre la ventana durante un instante y cierra sola; sirve para automatizar pruebas. |
| `--version` | Muestra cuántas entidades y acciones contiene el plan embebido. |

Si no se pasa ninguna opción y hay un entorno gráfico disponible (`DISPLAY` o `WAYLAND_DISPLAY`), el ejecutable abre la ventana. Si no lo hay, escribe la escena en la carpeta `salida`. Cualquier opción desconocida termina con error sin abrir una ventana.

## Otros comandos

```sh
./prosodia determinismo ejemplos/torre.prs --corridas 10
./prosodia medir ejemplos/torre.prs
./prosodia huella ejemplos/torre.prs
./prosodia --version
./herramientas/verificar.sh
```

- `determinismo` repite la ejecución y comprueba que las huellas coincidan.
- `medir` informa el tiempo de lectura y generación de la escena.
- `huella` ejecuta el plan del poema con el intérprete escrito en Prosodia.
- `verificar.sh` repite la construcción, las pruebas, las comprobaciones del ejecutable autónomo y una pasada con AddressSanitizer y UndefinedBehaviorSanitizer.

## Leer un archivo C como poema

```sh
./prosodia poema programa.c --salida poema.prs
```

El resultado es un poema en español que refleja los rasgos del archivo C —recursión, repetición, bifurcaciones, arreglos, cuentas y salidas— sin conservar identificadores, llaves, signos de igual, barras, cifras ni instrucciones traducidas literalmente. El poema generado se puede verificar, analizar y ejecutar como cualquier otro.

Hay cinco programas C de ejemplo y sus poemas ya generados en `ejemplos/c/`:

```sh
./prosodia poema ejemplos/c/burbuja.c --salida ejemplos/c/burbuja.prs
./prosodia compilar ejemplos/c/burbuja.prs --salida ./burbuja_auto
./burbuja_auto --offline salida_burbuja
```

La importación incluye todas las estrofas temáticas correspondientes a los rasgos detectados. Si el archivo no tiene rasgos reconocibles, el poema cae en una estrofa de voz por defecto.

## El léxico

Prosodia incluye `diccionarios/lexico.bin`, un corpus de 574.510 formas plegadas derivado de SpanishForge: 601.129 formas flexionadas y 51.518 lemas del español, más adverbios, preposiciones, pronombres, conjunciones, determinantes, interjecciones y numerales de `phrases.json`. Cada forma está clasificada como verbo, sustantivo, adjetivo, adverbio o funcional. Los participios regulares también generan sus variantes femeninas y plurales.

El archivo usa `mmap` y una tabla hash incorporada, de modo que el programa no recorre listas ni reconstruye la tabla en cada ejecución. La fuente, la licencia y el procedimiento reproducible de regeneración están en `diccionarios/LEEME.md` y `herramientas/actualizar_lexico.sh`.

## Cómo está organizado

| Ruta | Responsabilidad |
| --- | --- |
| `consola/prosodia.c` | Interfaz de consola y coordinación de los comandos. |
| `consola/mundo.c` | Análisis del poema: versos, entidades, acciones, modificadores y causalidad. |
| `consola/escena.c` | Simulación determinista, dibujo de cuadros, síntesis de audio y escritura de archivos. |
| `consola/reproductor.c` | Runtime autónomo con salida offline, ventana SDL2, audio y juego. |
| `consola/vivo.c` | Live coding y GUI SDL2 con editor de poema, compilación en vivo, escena, audio y modo consola. |
| `consola/lengua.c` | Carga del léxico binario, lematización y conteo de sílabas. |
| `consola/importar.c` | Conversión de un archivo C a un poema literario. |
| `consola/funciones.c` | Utilidades de archivos, procesos, normalización, SHA-256 y compilación auxiliar. |
| `nucleo/` | Compilador autohospedado de 63 versos y programa de arranque. |
| `nucleo/interprete/plan.prs` | Intérprete de planes escrito en Prosodia. |
| `ejemplos/` | Poemas de ejemplo para probar el sistema. |
| `ejemplos/c/` | Cinco programas C básicos y sus poemas generados. |
| `pruebas/` | Casos válidos, inválidos, mutaciones, determinismo y pruebas del núcleo. |
| `herramientas/` | Generador del léxico, extractor de frases y script de verificación de producción. |

## Núcleo de arranque

La carpeta `nucleo/` contiene un subconjunto de lenguaje con 63 versos de significado fijo. Su compilador está escrito en ese mismo subconjunto y se autocompila byte a byte: la etapa inicial produce un ejecutable, ese ejecutable se compila a sí mismo y ambas generaciones coinciden exactamente.

Ese núcleo se conserva separado del intérprete poético. Genera ejecutables ELF64 nativos y módulos WebAssembly con salida determinista. El contrato técnico está en `semilla/contrato.md`.

El intérprete de planes de `nucleo/interprete/plan.prs` se compila con el compilador autohospedado. `./prosodia huella` traduce el plan semántico de un poema a un guion de bytes y lo ejecuta en ese intérprete.

## Alcance actual

- El análisis léxico y semántico, y el dibujo de píxeles y audio, están implementados en C11.
- La capa de ejecución de planes está implementada en Prosodia y compilada por el núcleo autohospedado.
- Los ejecutables autónomos dependen de SDL2 en tiempo de ejecución para ventana y audio; el modo offline no lo necesita.
- El modo ventana está pensado para uso local. La GUI y el live coding requieren SDL2; el modo consola y offline funcionan sin SDL2.
- No se ejecuta el código producido por las mutaciones de prueba. Las pruebas reducen riesgo, pero no demuestran ausencia total de errores.

## Atribución de datos

El léxico binario se deriva de SpanishForge `forms-table` (CC BY-SA 4.0), con tablas de flexión derivadas de English Wiktionary mediante wiktextract / kaikki.org. La tabla de lemas asociada usa ODbL 1.0. La atribución completa y las licencias están en `diccionarios/LEEME.md`.

## Construcción y verificación manual

```sh
./construir
./probar
./herramientas/verificar.sh
```

`construir` deja los binarios en la raíz del proyecto (`prosodia`, `probar`) y en `binarios/`. Esas salidas están ignoradas por Git y se regeneran con el script de construcción.
