# Prosodia

Prosodia es un compilador de poesía a arte visual. Escribís un poema en español y lo traduce en una obra: imagen, animación, y más adelante sonido.

La fuente es un poema natural. La combinación de palabras define la obra.

## Uso

```sh
npm install
npm run dev
```

Abrí `http://127.0.0.1:5173`, escribí el poema, y la obra aparece.

## Modos

- Por defecto: determinista (misma fuente y semilla → misma obra).
- Semilla fija: el número de semilla cambia la obra.
- Azar: semilla aleatoria por render.

## Documentación

- Plan maestro: `docs/PLAN-MAESTRO.md`
- Filosofía: `docs/filosofia.md`
- Lenguaje: `docs/lenguaje.md`