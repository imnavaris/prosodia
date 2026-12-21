# Gramática poética

Prosodia se lee como poesía. Cada verso es una cláusula; la puntuación cambia su función, no la validez.

## Puntuación

- `.`: cierra la cláusula. Es opcional al final de línea; el compilador la repone.
- `,`: pausa interna. Separa la condición de su consecuencia y no corta el verso.
- `;`: pausa mayor. Separa dos cláusulas que se ejecutan en orden, como ` y `.
- `...`: difiere la cláusula. Se registra y no se ejecuta en ese verso.
- `!` y `?`: cierran la cláusula igual que `.`. Los signos `¡` y `¿` iniciales se ignoran.
- `:` y las comillas se conservan como signos del verso.

## Contracciones y nombres

- `del` se expande a `de el` y `al` a `a el` antes de componer.
- Los artículos iniciales no distinguen nombres: `el cofre del alba` y `cofre de el alba` son el mismo nombre.
- `A o sea B` crea un alias: mencionar `B` resuelve a `A`.
- Los nombres son frases completas, no una sola palabra.

## Conectores

- `y`: compone dos cláusulas en orden.
- `;`: igual que `y`, con pausa mayor.
- `pero`: compone ambas cláusulas en orden con marca de contraste.
- `o`: elige la cláusula izquierda; la derecha queda como alternativa.
- `o sea`: crea alias entre las frases que lo rodean.
- `aunque`: condición concesiva; la rama izquierda no impide la derecha.

## Desempate

Si dos lecturas empatan, gana la concordancia, luego la puntuación, luego la composición izquierda-derecha. Un verso sin estructura reconocible se conserva como nominal con identidad FNV-1a de sus octetos. Ningún verso se descarta.
