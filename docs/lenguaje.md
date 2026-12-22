# Lenguaje

Prosodia lee un poema en español y lo interpreta como una secuencia de operaciones visuales.

## Fuente

- Texto natural en español.
- Se aceptan puntuación y saltos de línea.
- No hay error de sintaxis.
- Inglés, otras palabras no españolas, cifras y símbolos: se aceptan, no fallan, no generan efecto.

## Tokenización

- Una palabra es una secuencia de letras Unicode (ASCII + UTF-8).
- La palabra se normaliza a minúsculas y se pliega (sin tildes) para clasificar: `corazón` == `corazon`.
- Signos: `,` pausa corta, `. ; :` pausa media, salto de línea pausa larga.

## Semántica

Cada palabra produce un rasgo:

- `dominio`: agua, fuego, aire, tierra, luz, sombra, cuerpo, emoción, movimiento, tiempo, sonido, forma, vida, muerte, ninguno.
- `clase`: sustantivo, verbo, adjetivo, adverbio, otro.
- `número`: singular, plural.
- `intensidad`: 0..3.
- `efecto`: luz, oscuro, calma, caos, energia, niebla, acuarela, tinta, neon, oleo, deriva, centro, ciclo.

El rasgo sale de dos fuentes:

1. **Tabla:** patrones exactos, raíces y sufijos, con dominio/clase/intensidad/efecto.
2. **Trainer:** modelo JS entrenado (char-n-grams + regresión logística) sobre el dataset. Cubre palabras fuera de la tabla y da contexto.

Los pesos del trainer se commitean (`trainer/pesos.js`). El dataset vive en `datos/` (wordnet, ud, wiktionary, procesado).

## Composición

- El orden importa.
- Cada palabra muta el estado global (luz, oscuridad, energía, caos, calma, niebla) y spawn partículas.
- Verbos aumentan energía; plural reduce levemente escala; pausa avanza la simulación.
- Oscuridad/miedo bajan luz y enfrían color; movimiento agrega deriva; azar aumenta caos.
- Misma fuente + misma semilla = misma obra. Con azar: semilla aleatoria.

## Salidas

- Canvas animado en el browser (Svelte).
- Imagen (PNG) descargable.
- Más adelante: sonido.