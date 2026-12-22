# Plan maestro: Prosodia → app web de poesía→arte

## Meta

Prosodia es un compilador de poesía a arte visual. El autor escribe un poema en español; Prosodia lo traduce en una obra visual (imagen, animación, más adelante sonido). Se reescribe como app web liviana: Svelte + Vite + JS puro. Sin C, sin VM, sin WASM.

## Qué muere (borrado total, sin archivo)

- `compilador/` — C: CLI, motor visual, semántica, corredor.
- `semilla/` — VM, ensamblador, arranque.
- `runtime/` — artefactos.
- `binarios/` — salidas y restos SDD.
- `lengua/dominios.tsv` — la tabla C (se regenera en JS).
- `pruebas/` — tests del C (se reescriben en JS).
- `construir`, `probar` — scripts del C.
- `docs/superpowers/specs/` y `plans/` — specs del C y del lenguaje.
- `historia git`: se empieza history nueva en el mismo repo (`origin`).

## Qué sobrevive (como idea, no como código)

- **Semántica:** dominio (agua, fuego, aire, tierra, luz, sombra, cuerpo, emoción, movimiento, tiempo, sonido, forma, vida, muerte), clase (sustantivo, verbo, adjetivo, adverbio), número, intensidad, efecto (luz, oscuro, calma, caos, energia, niebla, acuarela, tinta, neon, oleo, deriva, centro, ciclo).
- **Motor visual:** partículas, paletas por dominio, efectos, física simple.
- **Invariantes de `filosofia.md`:** orden importa, palabra española deja traza, determinista sin semilla, varia con `-a`, el poema es lenguaje natural.
- **Contrato de honestidad:** palabra no española / cifra / símbolo → sin efecto.

## Estructura nueva del repo

```
prosodia/
  src/            # core JS: semántica, motor visual, tokenización
    semantica.js  # clasificador (tabla + trainer)
    motor.js      # partículas, paletas, efectos
    texto.js      # tokenización, detector español
  app/            # frontend Svelte
    src/          # componentes, canvas
  trainer/        # script de entrenamiento JS
    entrenar.js   # char-n-grams + regresión logística
    pesos.js      # pesos commiteados (salida del trainer)
  datos/          # dataset, bien ordenado
    wordnet/      # WordNet es
    ud/           # UD Spanish treebanks
    wiktionary/   # Wiktionary es
    procesado/    # formato unificado (TSV/JSON)
  docs/           # filosofía, lenguaje, este plan
  pruebas/        # tests JS
  package.json    # deps: svelte, vite
```

## El trainer (decisión del operador: propio, en JS)

- Algoritmo: char-n-grams de la palabra + contexto → regresión logística (multiplicación de matrices + softmax).
- Entrenamiento: SGD offline, miles de palabras etiquetadas.
- Salida: `pesos.js`, commiteado. El browser solo hace inference.
- Sin Python, sin deps externas, sin fastText.

## El dataset (decisión del operador: los bajo yo, bien ordenado)

- WordNet es → sinónimos + glosas → dominio.
- UD Spanish → POS → clase.
- Wiktionary es → definiciones + POS → dominio/clase.
- Todo se procesa a un formato unificado en `datos/procesado/`.
- Meta: miles de palabras etiquetadas (no 300).

## Orden de trabajo

1. **Limpiar repo:** borrar C, VM, binarios, specs viejos. Empezar history nueva en `origin`.
2. **Bajar dataset:** WordNet es, UD, Wiktionary → `datos/` ordenado.
3. **Escribir trainer:** `trainer/entrenar.js` (char-n-grams + logística).
4. **Entrenar:** generar `pesos.js`, commitear.
5. **Construir app:** Svelte + Vite + JS, motor visual reescrito.
6. **Tests JS:** reescribir los 13 tests en JS.

## Pasos destructivos (requieren confirmación explícita)

- Borrar todo el código C y empezar history nueva en `origin`.
- Esto pierde la historia local. El remote (`github.com/imnavaris/prosodia`) tiene la vieja hasta el force-push.

## Verificación

- `npm run build` exit 0.
- Tests JS verdes.
- `npm run dev` levanta la app, poema → imagen.