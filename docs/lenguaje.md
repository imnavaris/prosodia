# Lenguaje

Prosodia lee un poema en español y lo interpreta como una secuencia de operaciones visuales.

## Fuente
- Texto natural en español.
- Se aceptan puntuación y saltos de línea.
- No hay error de sintaxis.
- Inglés u otras palabras no reconocidas como español: se aceptan, no fallan, no generan efecto visual.
- Cifras/signos en ejemplos canónicos: no.

## Tokenización
- Una palabra es una secuencia de letras Unicode (ASCII + UTF-8).
- La palabra se normaliza a minúsculas para clasificar.
- Signos: `,` pausa corta, `. ; :` pausa media, salto de línea pausa larga.

## Semántica
Cada palabra produce un rasgo:
- `dominio`: agua, fuego, aire, tierra, luz, sombra, cuerpo, emoción, movimiento, tiempo, sonido, forma, vida, muerte, ninguno.
- `clase`: sustantivo, verbo, adjetivo, adverbio, otro.
- `número`: singular/plural.
- `intensidad`: 0..3 (tabla + morfología).
- `efecto`: luz, oscuro, calma, caos, energia, niebla, acuarela, tinta, neon, oleo, deriva, centro, ciclo.

La tabla sale de `lengua/dominios.tsv` (tipos: palabra, raiz, sufijo, morfologia) y se genera en build (`compilador/tabla_semantica.h`).
Los acentos se pliegan a su base para clasificar: `corazón` y `corazon` son la misma palabra.
Raíces solo clasifican por prefijo si son `raiz`; las `palabra` solo match exacto.
Sufijos: el mas largo gana; morfologías componen clase sobre raíces sin clase.

## Composición
- El orden importa.
- Cada palabra agrega una capa/marca y muta estado global (luz, oscuridad, energía, caos, calma, niebla).
- Verbos aumentan energía; plural reduce levemente escala; pausa avanza simulación.
- Palabras de oscuridad/miedo bajan luz y enfrían color; movimiento agrega deriva/animación; azar aumenta caos.
- Misma fuente + misma semilla = misma obra. Sin semilla: resultado determinista derivado del poema. Con `-a/--azar`: semilla aleatoria.

## Salidas
- `ejecutar`: renderiza PPM/PNG.
- `empaquetar` (`compilar` alias): empaqueta poema + runner nativo.
- `vivo`: servidor local con canvas animado.
