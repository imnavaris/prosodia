# Prosodia

Prosodia toma un poema en español y lo convierte en una obra: imagen, y más adelante sonido, animación, juego o programa.

No hay que escribir código. No hay `fin`, ni variables, ni cuentas escritas como instrucciones. La fuente es un poema natural. La combinación de palabras define la obra.

## Uso

```sh
./construir
./prosodia ejecutar ejemplos/poema.prs -o obra.ppm
./prosodia compilar ejemplos/poema.prs -o poema
./poema -o obra.ppm
```

## Estado

Corte actual: generador visual nativo desde poema natural (`P6`/PPM). La semántica y el motor de escena siguen creciendo para soportar combinaciones más ricas (luz, movimiento, cámara, sonido, entrada, lógica de juego).

## Documentación

- Índice: `docs/INDEX.md`
