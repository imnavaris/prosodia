# Prosodia Runtime Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Reemplazar el analizador viejo por un léxico masivo clasificado, acelerar el motor, emitir ejecutables autónomos con ventana/audio/juego y agregar una capa Prosodia ejecutable.

**Architecture:** El host C11 conserva el compilador canónico de 63 versos. El nuevo módulo `lexico.c` carga un diccionario binario indexado. `mundo.c` analiza poemas con ese léxico. `escena.c` produce cuadros/audio. `reproductor.c` es un ELF autónomo que lee un plan embebido al final de sí mismo, reproduce offline o abre ventana SDL2 con juego. Un programa Prosodia en `nucleo/` ejecuta el visor de escena y se compila con el compilador autohospedado.

**Tech Stack:** C11, sh, GNU as/ld, SDL2, ALSA/PCM, canonical Prosodia bootstrap compiler.

**Spec:** `docs/superpowers/specs/2026-12-20-prosodia-interprete-y-runtime.md`

## Global Constraints

- Sin Python en ninguna parte.
- Linux x86-64.
- No romper los hashes ELF canónicos ni WASM.
- No nuevas líneas de comentarios en código existente.

## Review Focus

- Palabras con tilde y mayúsculas en el léxico masivo.
- Poemas con palabras fuera del corpus.
- Ejecutable autónomo movido fuera del repo.
- Ventana sin display disponible.
- Hashes deterministas en todas las corridas.

## Tasks

### Task 1: Léxico masivo y limpieza

**Files:** `herramientas/compilar_lexico.c`, `consola/lexico.c`, `consola/lexico.h`, `diccionarios/`, `consola/mundo.c`, `pruebas/probar.c`
- Descargar SpanishForge, convertir a `diccionarios/lexico.bin`.
- Eliminar `lengua.c`, pruebas viejas, sinergias y TOML de 1.500 lemas.
- Probar categoría, acentos, determinismo y palabra desconocida.

### Task 2: Motor y rendimiento

**Files:** `consola/mundo.c`, `consola/escena.c`, `consola/prosodia.c`
- Reemplazar escaneos por hash; reutilizar buffers; medir tiempo y memoria.

### Task 3: Ejecutable autónomo

**Files:** `consola/reproductor.c`, `consola/prosodia.c`, `construir`
- `compilar poema.prs --destino nativo --salida ruta` copia el reproductor y adjunta el plan serializado.
- Probar ejecución fuera del repo.

### Task 4: Ventana, audio y juego

**Files:** `consola/reproductor.c`
- SDL2 para ventana/audio; modo `--juego` con teclado y estado determinista; modo headless por defecto.

### Task 5: Capa Prosodia

**Files:** `nucleo/interprete/`, `construir`, `pruebas/probar.c`
- Programa Prosodia compilado por el compilador autohospedado que consume el plan y escribe la salida de escena; prueba de ejecución y determinismo.

### Task 6: Documentación y verificación

**Files:** `README.md`, `pruebas/resultados.txt`, `construir`
- Actualizar uso, licencias y límites; correr `./construir`, `./probar` y pruebas CLI.
