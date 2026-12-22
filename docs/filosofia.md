# Filosofía

Prosodia es un compilador de poesía a arte visual. La fuente es un poema natural. El motor lo interpreta, no lo ejecuta.

## Invariantes

- La fuente es un poema natural, no un programa. No hay sintaxis técnica que aprender.
- El orden de palabras importa. `mar` y `mar en` no son la misma obra.
- Cada palabra reconocida como española modifica el estado de la obra.
- La salida debe sentirse compuesta, no como stickers pegados.
- El movimiento se anima; no se simula con una imagen estática.
- Sin semilla explícita, el resultado es reproducible (determinista).
- Con azar, el resultado varia.
- Una palabra sola significa algo; dos palabras juntas significan otra cosa; el contexto cambia el significado.

## No-metas

- No hardcodear escenas literales (luna, estrella, casa) por nombre.
- No convertir el poema en un lenguaje de instrucciones.
- No exigir sintaxis técnica al autor.
- No depender de dependencias externas para el núcleo.
- No usar C, VM, ensamblador ni WASM. Es una app web.

## Contrato de honestidad

- Toda palabra reconocida como española deja traza.
- Palabras no reconocidas, no españolas, cifras y símbolos: no generan efecto.
- El motor es una interpretación generativa, no una traducción literal.
- El clasificador es tabla + trainer entrenado, no una lista de palabras a mano.