# Índice

## Carpetas

- `src/` — core JS. Semántica (`semantica.js`), motor visual (`motor.js`), tokenización (`texto.js`).
- `app/` — frontend Svelte. Componentes, canvas, controles.
- `trainer/` — script de entrenamiento en JS. `entrenar.js` (char-n-grams + regresión logística), `pesos.js` (pesos commiteados).
- `datos/` — dataset. `wordnet/`, `ud/`, `wiktionary/`, `procesado/` (formato unificado).
- `docs/` — filosofía, lenguaje, plan maestro, este índice.
- `pruebas/` — tests JS.
- `ejemplos/` — poemas de ejemplo (`.prs`).

## Documentos

- `PLAN-MAESTRO.md` — plan de reescritura a app web. Meta, qué muere, qué sobrevive, estructura, orden.
- `filosofia.md` — invariantes, no-metas, contrato de honestidad.
- `lenguaje.md` — contrato del lenguaje: fuente, tokenización, semántica, composición, salidas.

## Convención

Todo documento en español. Código, identificadores y diagnósticos en español. Sin Python, sin C, sin deps externas innecesarias.