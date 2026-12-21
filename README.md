# Prosodia

Prosodia toma un poema en español y lo convierte en una obra: imagen, animación, y más adelante sonido o juego.

La fuente es un poema natural. La combinación de palabras define la obra.

## Uso

```sh
./construir
./prosodia ejecutar ejemplos/poema.prs -o obra.ppm
./prosodia ejecutar ejemplos/poema.prs -o obra.png -s 1280x720
./prosodia ejecutar ejemplos/poema.prs -o obra.ppm -a
./prosodia compilar ejemplos/poema.prs -o poema
./prosodia vivo
```

## Modos
- Default: determinista (misma fuente => misma obra).
- `-a` / `--azar`: semilla aleatoria.
- `-r N`: semilla fija.

## Documentación

- Índice: `docs/INDEX.md`
