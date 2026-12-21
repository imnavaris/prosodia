# AGENTS.md

Guía operativa para agentes en Prosodia. Para uso, comandos de usuario y licencias ver `README.md`, `diccionarios/LEEME.md` y `semilla/contrato.md`. No duplicar aquí esa documentación.

> Nota sobre deriva documental: `docs/superpowers/` es histórico (p. ej. el plan menciona reemplazar `lengua.c` por `lexico.c`, pero el módulo real es `consola/lengua.c`). La fuente de verdad es el código, `./construir`, `./probar` y `semilla/contrato.md`.

## Restricciones duras

- **Plataforma y stack**: Linux x86-64 únicamente. C11 con `-Wall -Wextra -Werror -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE`, GNU `as`/`ld`, `sh`, SDL2 opcional. **Sin Python** en ninguna parte.
- **Idioma**: código, identificadores, diagnósticos, CLI y docs en español.
- **Determinismo**: misma entrada → mismos bytes/hashes en ELF, WASM, plan (`Mundo.hash`), cuadros PPM, audio WAV y traza `--juego-prueba`. No introducir reloj de pared, `rand()`, punteros ni estado sin inicializar en rutas deterministas.
- **Estilo**: los archivos C existentes prácticamente no llevan comentarios; mantener ese estilo conciso y sin código/comentarios de relleno.
- **No romper invariantes de arranque**:
  - `prosodiac_etapa1`, `prosodiac_etapa2` y `tercera` deben coincidir byte a byte (`.text`, `.rodata`, `.data`, `.inicio` y binario completo).
  - Los SHA-256 de `pruebas/determinismo/nucleo.sha256` y `pruebas/determinismo/ronda.sha256` están fijados.
  - La autocompilación en WebAssembly (`pruebas/wasm/probar.mjs`) debe producir el mismo ELF que el compilador nativo.
- **Artefactos**: no versionar `/prosodia`, `/probar`, `/binarios/`, `salida/` ni temporales (ver `.gitignore`). `diccionarios/lexico.bin` (~23 MiB) sí forma parte del repo.

## Arquitectura real (dos pipelines)

`consola/prosodia.c` decide el pipeline con `es_poema_extendido()`: si todas las líneas no vacías coinciden con el vocabulario de 63 versos (o alguna coincide con `<= 3` líneas), va al núcleo de arranque; si no, va al runtime de poema libre.

### 1. Núcleo de arranque (63 versos canónicos)

- `semilla/arranque.asm` (plantilla plana de **16 KiB** exactos, tabla de versos en offset `8192`, registros de `128` bytes) + `semilla/ensamblador.c` (freestanding `-nostdlib`) → `binarios/prosodiac_etapa0`.
- `construir` concatena en **este orden exacto**: `nucleo/lexico/lexemas.prs`, `nucleo/nativo/selector.prs`, `nucleo/nativo/enlaces.prs`, `nucleo/nativo/binario.prs` → `binarios/nucleo.prs`.
- `prosodiac_etapa2` compila `nucleo/interprete/plan.prs` → `binarios/interprete_plan` (opcodes de 1 byte: `1` `+1`, `2` `+2`, `3` `*2`, `4` emite `u64` LE y reinicia; termina en `\n`).
- `consola/funciones.c` concentra `normalizar_nfc`, `validar_ortografia`, `verificar`, `ejecutar_proceso`, `traducir_nativo`, `emitir_wasm` y `sha256_hex`.

### 2. Runtime de poema libre (español natural)

- `consola/lengua.c`: carga `diccionarios/lexico.bin` con `mmap` (`LEX2`), lematiza por tabla hash abierta, silabea y clasifica.
- `consola/mundo.c`: tokeniza UTF-8, divide líneas largas en versos por puntuación, clasifica palabras, construye `Mundo` (entidades, modificadores, reglas, causalidad), calcula `Mundo.hash` (`MUNDO1` + SHA-256) y serializa/deserializa.
- `consola/escena.c`: renderiza `192×108` RGB24 (`ESCENA_ANCHO`, `ESCENA_ALTO`) y audio mono `44100 Hz` `S16SYS`.
  - Offline / `reproductor`: `escena_cuadro()` y `escena_audio()`.
  - Tiempo real / `vivo`: `escena_cuadro_tiempo()` y `escena_audio_tramo()`.
- `consola/reproductor.c`: ELF autónomo que lee su propio plan embebido desde `/proc/self/exe`.
- `consola/vivo.c`: live coding SDL2 de dos paneles (edita, recompila por pulsación y reproduce audio en streaming) o modo consola/archivo sin display.
- `consola/importar.c`: `prosodia poema` (C → poema literario sin identificadores, llaves, operadores ni dígitos).

## Contratos críticos y trampas

- **Índices fijos del vocabulario**: `cargar_vocabulario()`, `verificar()` y `emitir_wasm()` en `consola/funciones.c` dependen del **índice exacto (0..62)** de los versos en `binarios/prosodiac_etapa2` (offset `8192`, paso `128`), y `emitir_wasm()` busca literalmente el saludo `"Canta la luz sobre el río.\n"` en la plantilla de 16 KiB. Reordenar o insertar versos en `semilla/arranque.asm` rompe el verificador y el emisor WASM.
- **Formato del binario autónomo (`empaquetar_nativo` / `cargar_plan_embebido`)**:
  `[ELF reproductor] + ["PROSPLN1" (8 B) + uint32 sizeof(Mundo) + struct Mundo cruda] + ["PRSPLAN1" (8 B) + uint64 plan_len]`.
  Cambiar campos o layout de `Mundo`, `EntidadMundo` o `ReglaMundo` en `consola/mundo.h` invalida ejecutables ya compilados; mantener sincronizados `construir_hash()`, `deserializar_mundo()` (validación estricta de rangos, `isfinite`, terminación NUL y hash hex) y `empaquetar_nativo()`.
- **Formato del léxico `LEX2`**: `4 B "LEX2" + u32 cantidad + u32 cap (potencia de 2) + cap * u32 offsets (0xffffffff vacío) + registros (u16 lp, u16 ll, u8 cat, u8 0, pleg, lema)`. Categorías: `0` Sustantivo, `1` Verbo, `2` Adjetivo, `3` Adverbio, `4` Funcional. `herramientas/compilar_lexico.c` y `consola/lengua.c` deben coincidir en layout, `fnv64` y plegado UTF-8.
- **`fnv64` y helpers Unicode compartidos**: `fnv64`, `cp_minuscula` y `cp_plegar` viven en `consola/funciones.c` (solo `herramientas/compilar_lexico.c` mantiene su copia autónoma de `fnv64`). Cambiar semilla/primo rompe búsquedas en `lexico.bin` y hashes de escena.
- **Palabras desconocidas (matiz importante)**:
  - `analizar_morfema()` (`consola/lengua.c`) devuelve `conocida = 0`, `categoria = "Sustantivo"` y `lema = palabra`.
  - `clasificar_palabras()` (`consola/mundo.c`) marca `!conocida` como `PAL_DESCONOCIDA`, que **no crea entidad**. `pruebas/probar.c` exige que `"FWFW\n"` produzca `0` entidades y `0` reglas. No "arreglar" esto sin revisar la spec y las pruebas.
- **Sin caída por entradas raras**: `analizar_mundo()` debe tolerar UTF-8 inválido, poemas muy largos y exceso de modificadores aplicando límites (`MUNDO_MAX_ENTIDADES=64`, `MUNDO_MAX_REGLAS=192`, `tam ∈ [0.05, 3.0]`, etc.). Solo texto completamente vacío devuelve `ERR_PRS_01`.
- **SDL2 opcional**: `construir` define `-DUSAR_SDL=1` solo si `pkg-config --exists sdl2`. Todo código SDL2 en `reproductor.c` y `vivo.c` debe quedar bajo `#ifdef USAR_SDL` y degradar limpiamente a modo offline/consola.
- **Resolución de rutas y variables de entorno**:
  - `prosodia` y `probar` toman `raiz` desde `/proc/self/exe`.
  - `binarios/vivo` vive un nivel abajo: lee `PROSODIA_RAIZ` o sube al directorio padre de `/proc/self/exe`. Si ejecutás `binarios/vivo` directo, pasá `PROSODIA_RAIZ=.`.
  - `PROSODIA_REPRODUCTOR` sustituye la plantilla de `binarios/reproductor` (usado por `herramientas/verificar.sh` con ASan).
  - `PROSODIA_MUTACIONES` (`1..10000`, por defecto `10000`) ajusta las mutaciones de `./probar`.
- **Compatibilidad de subcomandos**:
  - `analizar`, `huella` y `--destino mundo`: solo poemas libres.
  - `--destino wasm`: solo núcleo canónico.
  - `--ver` y `--juego`: solo `--destino nativo`.
  - En ejecutables autónomos, cualquier opción desconocida debe devolver código `2` sin abrir ventana.
- **Rendimiento interactivo**: `vivo.c` llama a `analizar_mundo()` en cada tecla (`TEXTINPUT`/`RETURN`/`BACKSPACE`). Evitar escaneos lineales innecesarios, E/S de disco o asignaciones globales en esa ruta.
- **Límites**: fuente canónica `<= 65535` B, bloques anidados `<= 4096`, `escena_audio_tramo <= 44100 * 10` muestras, `deserializar_mundo`: `cuadros ∈ [1, 3600]`, `muestras ∈ [1, 44100 * 60]`.

## Pruebas y verificación

```sh
./construir
./probar
PROSODIA_MUTACIONES=200 ./probar
./herramientas/verificar.sh
```

- `pruebas/validos/` y `pruebas/invalidos/` deben contener exactamente **100** archivos `.prs` cada uno. En `validos/`, el número tras el primer `-` es cuántas veces debe imprimirse `"Canta la luz sobre el río.\n"`. En `invalidos/`, el prefijo antes del primer `-` es el `Diagnostico.codigo` exacto esperado.
- `probar_wasm()` se omite si `node` no está instalado.
- `herramientas/verificar.sh` ejecuta build, pruebas, determinismo de ejemplos, `huella`, `vivo --prueba`, GUI/ventana con `SDL_VIDEODRIVER=dummy` y `SDL_AUDIODRIVER=dummy` (si hay SDL2), `compilar --ver` sin display, ejecutable autónomo y una pasada completa con ASan/UBSan + LeakSanitizer.
- `./herramientas/actualizar_lexico.sh` regenera `diccionarios/lexico.bin` (requiere red, `curl`, `unzip` y verifica SHA-256 fijados de SpanishForge). No ejecutarlo salvo cambio explícito del léxico.
- No editar `pruebas/resultados.txt` con cifras inventadas; actualizarlo solo tras correr `./probar`.

## Antes de cambiar código

- Si tocás `consola/mundo.h` o `consola/mundo.c`: revisá `deserializar_mundo()`, `construir_hash()`, `escena.c`, `reproductor.c`, `vivo.c` y `probar_mundo()`.
- Si tocás `consola/escena.c`: verificá determinismo (`./prosodia determinismo`) y compilación sin SDL2 y con SDL2 (`vivo` usa `escena_cuadro_tiempo` y `escena_audio_tramo`).
- Si tocás `consola/lengua.c` o `herramientas/compilar_lexico.c`: validá que `LEX2` siga siendo compatible con el `diccionarios/lexico.bin` existente (o regenerá si cambia el formato).
- Si tocás `semilla/` o `nucleo/`: verificá el punto fijo en `./construir`, los `.sha256` en `pruebas/determinismo/` y `pruebas/wasm/probar.mjs`.
- Al terminar cambios sustanciales, ejecutá `./herramientas/verificar.sh` (o al menos `./construir && ./probar` si solo cambiaste un área acotada, aclarando qué quedó sin correr).
