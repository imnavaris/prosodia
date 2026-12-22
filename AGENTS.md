# AGENTS.md

Guía operativa para agentes en Prosodia.

## Restricciones duras

- Node/npm, Svelte, Vite, JavaScript. Sin Python, sin C, sin VM, sin WASM.
- Código, identificadores, diagnósticos y documentos en español.
- Compilación determinista: misma fuente, léxico y semilla producen la misma obra.
- El motor es una interpretación generativa, no una traducción literal.
- Solo español en Prosodia: palabra ajena, cifra o símbolo no generan efecto.
- Nunca hay error de sintaxis ni de ejecución por datos.
- El clasificador es tabla + trainer JS (char-n-grams + regresión logística), pesos commiteados.
- El dataset vive en `datos/`, procesado a formato unificado.

## Verificación

```sh
npm install
npm run build
npm test
```