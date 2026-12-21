# Prosodia: superficie poética y autohospedaje breve — Plan de implementación

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Reemplazar la superficie de pila por un lenguaje poético expresivo (sin signos matemáticos, sin inglés, sin cifras, sin formas obvias tipo "más/menos") y entregar un compilador autohospedado breve con punto fijo real.

**Architecture:** La etapa 0 en C (`compilador/compilador.c`) compila la nueva gramática poética a bytecode de la semilla VM y produce ELF con pie `PRSB1`. La semilla (`semilla/ensamblador.c`) gana las primitivas faltantes para voces/coros/libros/cantos/números en letras. El compilador autohospedado (`compilador/fuente.prs`) se reescribe en ese núcleo poético como tabla corta de reglas; `construir` verifica `etapa1 -> etapa2 -> etapa3` y `cmp etapa2 etapa3`.

**Tech Stack:** Linux x86-64, C11, ensamblador GNU, shell POSIX, semilla VM existente, sin Python.

**Spec:** `docs/superpowers/specs/2026-12-21-prosodia-lenguaje-expresivo-y-compilador-breve-design.md`

## Global Constraints

- Solo español en fuentes `.prs`: sin palabras inglesas, sin signos matemáticos `+ - * / = < >`, sin cifras; números escritos en letras.
- Sin formas obvias tipo `A más B` / `A menos B`; usar variaciones poéticas definidas por el spec.
- Sin letras sueltas como placeholders/nombres técnicos en `.prs` ni en ejemplos; nombres poéticos completos.
- Gramática y semántica total: ningún verso aborta por sintaxis o datos; división/reparto por cero da nada; índices fuera de rango dan neutro.
- Compilador autohospedado real: `binarios/etapa2` y `binarios/etapa3` idénticos byte a byte.
- Sin Python. Sin comentarios nuevos en código. Código/identificadores/mensajes en español.
- No versionar artefactos generados (`prosodia`, `binarios/`, `runtime/abl.bin`, `/tmp`).
- Verificación obligatoria antes de cerrar: `./construir && ./probar && ./herramientas/verificar.sh`.

## Review Focus

- Entrada con bytes UTF-8 inválidos o emoji: compila y corre sin abortar; produce nominal/neutro estable.
- Nombre no ligado: no aborta; da nominal/neutro según contexto definido.
- Reparto por nada y resto al repartirse entre nada: resultado `0`, código de salida `0`.
- Colección/libro/canto vacío o índice fuera de rango: devuelve neutro, no aborta.
- Fuente vacía: compila a programa neutro que termina con código `0`.

---

### Task 1: Congelar la superficie y limpiar el falso autohospedaje

**Files:**
- Modify: `construir`
- Modify: `herramientas/verificar.sh`
- Modify: `pruebas/ejecutar.sh`
- Modify: `pruebas/autohospedaje/verificar.sh`
- Delete: `compilador/fuente.prs`
- Modify: `README.md`
- Modify: `docs/INDEX.md`

**Interfaces:**
- Consumes: spec aprobado.
- Produces: arnés que no afirma autohospedaje falso; `construir` no copia `prosodia` como `etapa2/etapa3`; hay prueba de autohospedaje real pendiente pero honesta.

- [ ] **Step 1: Escribir la prueba de autohospedaje real que falla**

```sh
# pruebas/autohospedaje/verificar.sh
set -eu
cd "$(dirname "$0")/../.."
./construir
binarios/etapa1 < compilador/fuente.prs > /tmp/prosodia-etapa2
chmod +x /tmp/prosodia-etapa2
/tmp/prosodia-etapa2 < compilador/fuente.prs > /tmp/prosodia-etapa3
cmp /tmp/prosodia-etapa2 /tmp/prosodia-etapa3
```

- [ ] **Step 2: Ejecutarla para ver el rojo**

Run: `sh pruebas/autohospedaje/verificar.sh; echo rc=$?`
Expected: FAIL (falta `etapa1` real o `fuente.prs` nuevo).

- [ ] **Step 3: Ajustar `construir` y docs al estado honesto**

`construir` compila semilla y etapa 0 C (`prosodia`), genera `binarios/etapa1` solo cuando exista el compilador poético compilable; no copia `prosodia` a `etapa2/etapa3`. `README` declara que el autohospedaje breve está en construcción y apunta al spec nuevo.

- [ ] **Step 4: Verificar**

Run: `./construir; echo rc=$?`
Expected: PASS.

- [ ] **Step 5: Commit**

```bash
git add construir herramientas/verificar.sh pruebas/ejecutar.sh pruebas/autohospedaje/verificar.sh README.md docs/INDEX.md
git rm -f compilador/fuente.prs
git commit -m "chore: reset false self-hosting pipeline"
```

### Task 2: Números en letras y lectura poética en la semilla

**Files:**
- Modify: `semilla/ensamblador.c`
- Modify: `semilla/subconjunto.md`
- Test: `pruebas/semilla/numeros.prs`
- Test: `pruebas/semilla/voz.prs`

**Interfaces:**
- Consumes: semilla actual.
- Produces: parser de números en letras (`cero`..`novecientos noventa y nueve` como mínimo inicial, extensible) y lectura de voz/entrada útil para la etapa 0; pruebas de semilla verdes.

- [ ] **Step 1: Escribir pruebas de semilla que fallen**

`pruebas/semilla/numeros.prs` usa `Nace el número cuarenta y dos.` y sale con ese valor por escritura decimal. `pruebas/semilla/voz.prs` usa `Lee la voz.` / `Comparo voces.` sobre entrada fija.

- [ ] **Step 2: Ejecutar rojo**

Run: `./construir && binarios/prosodia_semilla < pruebas/semilla/numeros.prs > /tmp/n && chmod +x /tmp/n && /tmp/n; echo rc=$?`
Expected: FAIL.

- [ ] **Step 3: Implementar mínimo**

Agregar decodificador de números en letras y mantener compatibilidad interna solo si no rompe la regla de fuente `.prs` (la fuente `.prs` no usará cifras). Documentar en `semilla/subconjunto.md`.

- [ ] **Step 4: Verificar**

Run: `./construir && sh pruebas/ejecutar.sh; echo rc=$?`
Expected: PASS para pruebas de semilla.

- [ ] **Step 5: Commit**

```bash
git add semilla/ensamblador.c semilla/subconjunto.md pruebas/semilla
git commit -m "feat: parse poetic numbers in bootstrap seed"
```

### Task 3: Etapa 0 C para el núcleo poético mínimo

**Files:**
- Modify: `compilador/compilador.c`
- Modify: `herramientas/verificar.sh`
- Test: `pruebas/lenguaje/expresion.prs`
- Modify: `pruebas/ejecutar.sh`

**Interfaces:**
- Consumes: semilla con números en letras.
- Produces: `./prosodia compilar/ejecutar` entiende ligadura `vale`, expresiones poéticas (`abrazo`, `lo que queda ... sin ...`, `repetido ... veces`, `repartido entre ...`), `Proclamo`, `Trazo un silencio`, `Si`, `Mientras`, `Fin`.

- [ ] **Step 1: Escribir pruebas rojas**

`pruebas/lenguaje/expresion.prs`:
```prosodia
La cuenta vale el abrazo de el número dos con el número tres.
Proclamo la cuenta.
Trazo un silencio.
Fin.
```
Expected output: `5`.

- [ ] **Step 2: Correr rojo**

Run: `./construir && ./prosodia ejecutar pruebas/lenguaje/expresion.prs; echo rc=$?`
Expected: FAIL.

- [ ] **Step 3: Implementar parser/evaluador mínimo en C**

Agregar análisis de expresiones y cláusulas poéticas; eliminar dependencia de la vieja sintaxis de pila en ejemplos/pruebas nuevas. Mantener nombres internos C en español.

- [ ] **Step 4: Verificar**

Run: `./construir && ./prosodia ejecutar pruebas/lenguaje/expresion.prs; echo rc=$?`
Expected: `5` y `rc=0`.

- [ ] **Step 5: Commit**

```bash
git add compilador/compilador.c pruebas/lenguaje/expresion.prs pruebas/ejecutar.sh
git commit -m "feat: compile poetic core expressions"
```

### Task 4: Control poético y entrada poética

**Files:**
- Modify: `compilador/compilador.c`
- Modify: `pruebas/aplicaciones/calculadora.sh`
- Modify: `ejemplos/calculadora.prs`
- Modify: `pruebas/ejecutar.sh`

**Interfaces:**
- Consumes: Task 3.
- Produces: calculadora poética funcionando con entrada `siete reúne cinco` / `nueve reparte nada` (según formato final elegido) sin signos ni cifras.

- [ ] **Step 1: Escribir prueba roja de calculadora**

```sh
salida=$(printf 'siete reúne cinco\nnueve reparte nada\nveinte despoja tres\nseis brota siete\n' | ./prosodia ejecutar ejemplos/calculadora.prs)
esperado=$(printf 'doce\nnada\ndiecisiete\ncuarenta y dos')
```

Nota: si la salida numérica se define como número decimal interno por ahora, fijar contrato explícito en prueba y doc; no mezclar formatos.

- [ ] **Step 2: Correr rojo**

Run: `sh pruebas/aplicaciones/calculadora.sh; echo rc=$?`
Expected: FAIL.

- [ ] **Step 3: Implementar**

Soportar `lo que escucho`, lectura de voz del aliento, comparaciones `nace en`/`es`, `Si`, y expresiones aritméticas poéticas. Reescribir `ejemplos/calculadora.prs`.

- [ ] **Step 4: Verificar**

Run: `sh pruebas/aplicaciones/calculadora.sh; echo rc=$?`
Expected: PASS.

- [ ] **Step 5: Commit**

```bash
git add compilador/compilador.c ejemplos/calculadora.prs pruebas/aplicaciones/calculadora.sh pruebas/ejecutar.sh
git commit -m "feat: poetic calculator with poetic input"
```

### Task 5: Repetición, coros y rombo ASCII

**Files:**
- Modify: `compilador/compilador.c`
- Modify: `ejemplos/ascii.prs`
- Modify: `pruebas/aplicaciones/ascii.sh`
- Modify: `pruebas/lenguaje/poesia.prs`

**Interfaces:**
- Consumes: Task 4.
- Produces: `Mientras`, `Repito ... tantas veces como ...`, comparaciones con la nada, y rombo ASCII en pocas estrofas.

- [ ] **Step 1: Prueba roja**

Actualizar `pruebas/aplicaciones/ascii.sh` para entrada poética/numérica definida por spec y salida rombo exacta.

- [ ] **Step 2: Correr rojo**

Run: `sh pruebas/aplicaciones/ascii.sh; echo rc=$?`
Expected: FAIL.

- [ ] **Step 3: Implementar mínimo**

Agregar bucles, repetición contada y evaluación de condiciones. Reescribir `ejemplos/ascii.prs` al estilo del spec.

- [ ] **Step 4: Verificar**

Run: `sh pruebas/aplicaciones/ascii.sh; echo rc=$?`
Expected: PASS.

- [ ] **Step 5: Commit**

```bash
git add compilador/compilador.c ejemplos/ascii.prs pruebas/aplicaciones/ascii.sh pruebas/lenguaje/poesia.prs
git commit -m "feat: poetic loops and ascii poem"
```

### Task 6: Primitivas de compilador (voces, coros, libros, cantos)

**Files:**
- Modify: `semilla/ensamblador.c`
- Modify: `semilla/subconjunto.md`
- Modify: `compilador/compilador.c`
- Test: `pruebas/semilla/estructuras.prs`

**Interfaces:**
- Consumes: Tasks 2-5.
- Produces: operaciones necesarias para el compilador autohospedado: voces, longitud, prefijo, trozo, cifra de voz, coro, libro, canto, sombra propia.

- [ ] **Step 1: Prueba roja de semilla**

Caso pequeño que crea coro/libro/canto, guarda/lee y emite un resultado.

- [ ] **Step 2: Correr rojo**

Run: `./construir && binarios/prosodia_semilla < pruebas/semilla/estructuras.prs > /tmp/e && chmod +x /tmp/e && /tmp/e; echo rc=$?`
Expected: FAIL.

- [ ] **Step 3: Implementar mínimo**

Exponer las primitivas ya agregadas con nombres poéticos estables; completar las faltantes. Mantener límites seguros.

- [ ] **Step 4: Verificar**

Run: `./construir && sh pruebas/ejecutar.sh; echo rc=$?`
Expected: PASS.

- [ ] **Step 5: Commit**

```bash
git add semilla/ensamblador.c semilla/subconjunto.md compilador/compilador.c pruebas/semilla/estructuras.prs
git commit -m "feat: add poetic data primitives for compiler"
```

### Task 7: Compilador autohospedado breve y punto fijo real

**Files:**
- Create: `compilador/fuente.prs`
- Modify: `construir`
- Modify: `pruebas/autohospedaje/verificar.sh`
- Modify: `pruebas/ejecutar.sh`

**Interfaces:**
- Consumes: Tasks 1-6.
- Produces: compilador poético breve que lee fuente, compila el subconjunto necesario y emite ELF semilla+bytecode; punto fijo `cmp etapa2 etapa3`.

- [ ] **Step 1: Prueba roja**

Run: `sh pruebas/autohospedaje/verificar.sh; echo rc=$?`
Expected: FAIL.

- [ ] **Step 2: Implementar compilador poético mínimo**

Escribir `compilador/fuente.prs` como tabla corta de reglas/hechizos. Priorizar claridad poética y brevedad; sin cubrir características no usadas por sí mismo.

- [ ] **Step 3: Ajustar `construir`**

Generar:
```sh
./prosodia compilar compilador/fuente.prs -o binarios/etapa1
binarios/etapa1 < compilador/fuente.prs > binarios/etapa2
chmod +x binarios/etapa2
binarios/etapa2 < compilador/fuente.prs > binarios/etapa3
cmp binarios/etapa2 binarios/etapa3
```

- [ ] **Step 4: Verificar**

Run: `./construir && sh pruebas/autohospedaje/verificar.sh; echo rc=$?`
Expected: PASS.

- [ ] **Step 5: Commit**

```bash
git add compilador/fuente.prs construir pruebas/autohospedaje/verificar.sh pruebas/ejecutar.sh
git commit -m "feat: add brief self-hosted poetic compiler"
```

### Task 8: Verificación total y limpieza

**Files:**
- Modify: `herramientas/verificar.sh`
- Modify: `README.md`
- Modify: `AGENTS.md`
- Modify: `docs/INDEX.md`
- Modify: `pruebas/gramatica/*`
- Modify: `pruebas/semantica/*`
- Modify: `pruebas/totalidad/*` (si existe)

**Interfaces:**
- Consumes: Tasks 1-7.
- Produces: suite verde, docs honestas, sin rastros de sintaxis vieja en ejemplos/pruebas.

- [ ] **Step 1: Agregar/verificar guardas**

`herramientas/verificar.sh` falla si aparece `[0-9]`, signos prohibidos, o palabras inglesas prohibidas en `.prs` (lista explícita).

- [ ] **Step 2: Correr verificación completa**

Run: `./construir && ./probar && ./herramientas/verificar.sh; echo rc=$?`
Expected: PASS.

- [ ] **Step 3: Actualizar docs**

`README.md` con ejemplos poéticos reales. `AGENTS.md` con regla de no cifras/signos/inglés. `docs/INDEX.md` con spec y plan nuevo.

- [ ] **Step 4: Commit**

```bash
git add herramientas/verificar.sh README.md AGENTS.md docs/INDEX.md pruebas ejemplos lengua
git commit -m "chore: verify poetic surface and document compiler"
```

## Notas de ejecución

- No usar stash ni comandos que reescriban historial ni borrar cambios ajenos.
- Si una regla rompe compatibilidad, migrar ejemplos/pruebas en la misma tarea.
- Antes de declarar cierre: mostrar salida de `./construir`, `./probar`, `./herramientas/verificar.sh` y `cmp` de etapas.
