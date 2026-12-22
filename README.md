# Prosodia

Prosodia es un **compilador de poesía a arte visual**. Escribís un poema en español y lo traduce en una obra: imagen, animación, y más adelante sonido.

La fuente es un poema natural, no un programa. No hay sintaxis técnica que aprender. La combinación de palabras define la obra.

## Cómo funciona

1. **Tokenización:** el poema se parte en palabras. Palabras ajenas al español, cifras y símbolos se ignoran: no generan efecto.
2. **Semántica:** cada palabra española recibe un rasgo — `dominio`, `clase`, `número`, `intensidad`, `efecto` — desde una tabla y un clasificador entrenado.
3. **Motor visual:** los rasgos mutan un estado (luz, oscuridad, energía, caos, niebla) y spawn partículas. El orden importa: una palabra cambia lo que la rodea.
4. **Render:** la obra se dibuja en canvas. Determinista con semilla fija; varia con azar.

## Estructura del repo

```
prosodia/
  src/        core JS: semántica, motor visual, tokenización
  app/        frontend Svelte
  trainer/    script de entrenamiento (char-n-grams + regresión logística)
  datos/      dataset: wordnet, ud, wiktionary, procesado
  docs/       filosofía, lenguaje, plan maestro
  pruebas/    tests JS
```

## Uso

```sh
npm install
npm run dev
```

Abrí `http://127.0.0.1:5173`, escribí el poema, y la obra aparece.

## Modos

- **Por defecto:** determinista. Misma fuente y semilla → misma obra.
- **Semilla fija:** el número de semilla cambia la obra de forma reproducible.
- **Azar:** semilla aleatoria por render.

## Documentación

- Plan maestro: `docs/PLAN-MAESTRO.md`
- Filosofía e invariantes: `docs/filosofia.md`
- Contrato del lenguaje: `docs/lenguaje.md`
- Índice de carpetas y docs: `docs/INDEX.md`