# Prosodia: léxico masivo, rendimiento y ejecución autónoma

## Intent

Convertir el intérprete poético de Prosodia en un sistema autocontenido: léxico español masivo clasificado, motor rápido y determinista, ejecutables autónomos con ventana/audio/juego y una capa de ejecución escrita en Prosodia.

## Goals

- Eliminar pruebas viejas y el camino de pesos/sinergias.
- Cargar un léxico masivo desde datos abiertos y clasificarlo por categoría, flexión y dominio.
- Reducir el costo de análisis y ejecución con búsqueda hash y buffers reutilizados.
- Compilar poemas libres a un ELF autónomo con el plan escénico embebido.
- Ofrecer ventana SDL2, audio PCM y un modo de juego determinista.
- Agregar una capa de intérprete en Prosodia compilada por el compilador autohospedado.

## Non-goals

- No reemplazar el contrato de los 63 versos canónicos.
- No usar Python.
- No depender de una carpeta externa al ejecutable autónomo.

## Constraints

- Linux x86-64, C11, ensamblador y shell.
- Salida determinista: misma fuente, mismos hashes.
- Las palabras desconocidas nunca fallan.

## Approaches

1. **Host C + núcleo Prosodia (elegida):** el análisis léxico y la serialización se apoyan en tablas hash; la capa de ejecución escénica se expresa en un `.prs` Prosodia compilado por el compilador autohospedado. C/asm queda como frontera de sistema operativo, ventana y audio.
2. **Solo C:** más rápida de terminar, pero no cumple la capa Prosodia.
3. **Solo 63 versos:** sin archivos, SDL ni audio sin extender la ABI; descartada.

## Data source

SpanishForge `phrases-data`: `forms-table` (CC BY-SA 4.0) y `lemma-table` (ODbL 1.0). Se conserva atribución y licencia en `diccionarios/`.
