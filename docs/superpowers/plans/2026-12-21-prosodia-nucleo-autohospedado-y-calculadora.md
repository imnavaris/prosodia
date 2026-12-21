# Prosodia: núcleo autohospedado y calculadora/ASCII — Plan de implementación

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Reconstruir Prosodia desde cero como lenguaje total en español poético, con compilador autohospedado en punto fijo y backend ELF64 directo, capaz de ejecutar una calculadora y arte ASCII en terminal.

**Architecture:** Una semilla mínima en ensamblador arranca un compilador escrito en un subconjunto de Prosodia; ese compilador se compila a sí mismo hasta punto fijo y luego se amplía con lexer total, gramática categorial, léxico, semántica total y emisor ELF64. El runtime mínimo en C11 expone primitivas por ABI fija y se embebe en cada binario generado.

**Tech Stack:** Linux x86-64, ensamblador GNU, C11 freestanding, shell POSIX, sin Python, SDL2 no requerido en este plan.

**Spec:** `docs/superpowers/specs/2026-12-21-prosodia-lenguaje-total-design.md`

## Global Constraints

- Linux x86-64 únicamente; sin Python en ninguna parte.
- Código, identificadores, diagnósticos y documentación en español.
- Compilación determinista: misma fuente, léxicos y runtime producen los mismos bytes.
- Autohospedaje: etapas 2 y 3 del compilador idénticas byte a byte.
- Nunca hay error de sintaxis ni de ejecución por datos: toda entrada compila y todo resultado está definido.
- Cada palabra del léxico tiene descriptor semántico único; no hay dos palabras equivalentes.
- Sin lógica de dibujo, sonido o juego en C; el runtime solo expone primitivas.
- Artefactos generados (`prosodia`, `binarios/`, `salida/`, temporales) no se versionan.

## Revisión de arranque

La ejecución mostró que el subconjunto de 21 versos es demasiado bajo nivel para escribir el compilador completo. La semilla se amplía con variables nombradas en celdas (`Guardo en <nombre>.`, `Traigo de <nombre>.`), acceso a bytes (`Traigo el byte.`, `Guardo el byte.`) y salto por cero (`Si la cima es cero, salto a <nombre>.`). El compilador de `compilador/` se escribe en este subconjunto ampliado, ejecutado por la semilla en la etapa 1, y emite ELF64 nativo desde la etapa 2; el punto fijo se verifica comparando etapa 2 contra etapa 3, ambas ELF64 nativas.

## Review Focus

- UTF-8 inválido, emojis, números y raíces desconocidas: compilan a valor nominal con identidad única, sin error ni descarte.
- Agotamiento de pila, memoria o recursión: devuelve resultado por defecto definido, nunca aborta.
- Palabra repetida entre léxico base y léxico temático: gana el último importado salvo definición explícita del poema.
- Verso sin estructura reconocible: aplica el desempate determinista hasta composición izquierda-derecha; no se descarta.
- Poema vacío: compila a programa neutro que termina con código 0.
- Sinónimos en las 2000 palabras: el verificador exige descriptores distintos, no glosas distintas.

---

### Task 1: Reescritura limpia y arnés de construcción

**Files:**
- Delete: `consola/`, `nucleo/`, `diccionarios/`, `binarios/`, `ejemplos/`, `pruebas/`, `herramientas/`, `semilla/`, `docs/superpowers/specs/2026-12-20-*`, `docs/superpowers/plans/2026-12-20-*`, `prosodia`, `probar`, `construir`
- Create: `construir`, `probar`, `README.md`, `AGENTS.md`, `docs/INDEX.md`
- Keep sin cambios: `docs/superpowers/specs/2026-12-21-prosodia-lenguaje-total-design.md`

**Interfaces:**
- Consumes: nada.
- Produces: raíz limpia con directorios `semilla/`, `compilador/`, `lengua/`, `runtime/`, `biblioteca/`, `ejemplos/`, `pruebas/`, `herramientas/`; `./construir` exit 0; `./probar` exit 0.

- [ ] **Step 1: Borrar el código legado y crear la estructura nueva**

```bash
rm -rf consola nucleo diccionarios binarios ejemplos pruebas herramientas semilla prosodia probar construir \
  docs/superpowers/specs/2026-12-20-prosodia-interprete-y-runtime.md \
  docs/superpowers/plans/2026-12-20-prosodia-runtime.md
mkdir -p semilla compilador lengua runtime biblioteca ejemplos pruebas/herramientas
```

- [ ] **Step 2: Escribir `construir` y `probar` mínimos**

`construir` valida plataforma Linux x86-64, crea `binarios/` y termina 0. `probar` ejecuta `pruebas/ejecutar.sh` si existe y propaga su código. Ambos con `set -eu` y `chmod +x`.

- [ ] **Step 3: Verificar arnés**

Run: `./construir && ./probar; echo $?`
Expected: `0`.

- [ ] **Step 4: Escribir `README.md`, `AGENTS.md` y `docs/INDEX.md`**

`README.md` describe el lenguaje total, comandos y estructura. `AGENTS.md` copia las restricciones duras del spec y los comandos de verificación. `docs/INDEX.md` indexa el spec y este plan.

- [ ] **Step 5: Commit**

```bash
git add -A
git commit -m "chore: clean legacy code and add build harness"
```

---

### Task 2: Semilla y subconjunto de arranque

**Files:**
- Create: `semilla/arranque.asm`, `semilla/ensamblador.c`, `semilla/subconjunto.md`, `pruebas/semilla/suma.prs`, `pruebas/semilla/esperado_suma.txt`
- Modify: `construir`

**Interfaces:**
- Consumes: arnés de Task 1.
- Produces: `binarios/prosodia_semilla < fuente.prs > binario_elf`, que compila el subconjunto de arranque a ELF64 ejecutable.

Subconjunto exacto (máquina de pila, memoria plana de 16 MiB, celdas de 64 bits little-endian, etiquetas `<nombre>` con minúsculas y dígitos):

| Verso | Efecto |
| --- | --- |
| `Nace la nada.` | apila 0 |
| `Nace el número <n>.` | apila entero decimal no negativo |
| `Nace la letra <c>.` | apila código del carácter ASCII `<c>` |
| `Copio la cima.` | duplica cima |
| `Olvido la cima.` | descarta cima |
| `Cambio la cima.` | intercambia las dos cimas |
| `Sumo.` / `Resto.` / `Multiplico.` / `Divido.` / `Módulo.` | pop b, pop a, apila resultado; división o módulo por cero da 0 |
| `Comparo.` | pop b, pop a, apila -1, 0 o 1 |
| `Traigo de la memoria.` | pop dirección, apila celda |
| `Guardo en la memoria.` | pop dirección, pop valor, guarda celda |
| `Etiqueta <nombre>.` | marca posición |
| `Salto a <nombre>.` | salto incondicional |
| `Si la cima no es cero, salto a <nombre>.` | pop y salta si distinto de 0 |
| `Marco llamada a <nombre>.` | apila retorno y salta |
| `Vuelvo.` | retorna a dirección en cima |
| `Pido al sistema <n>.` | pop rdi, pop rsi, pop rdx; syscall Linux `n`; apila rax |
| `Fin.` | syscall exit con código 0 |

Líneas vacías se ignoran. Etiqueta indefinida o verso fuera de tabla: el ensamblador de semilla aborta con código 2 y diagnóstico `SEM_ERR`.

- [ ] **Step 1: Escribir el test de semilla**

`pruebas/semilla/suma.prs` apila 20 y 22, `Sumo.`, convierte el resultado sumando 48 y pide syscall 1 (write) con un buffer de memoria sembrado, luego `Fin.`. `pruebas/semilla/esperado_suma.txt` contiene `42`.

- [ ] **Step 2: Implementar semilla y ejecutar test**

Run: `./construir && binarios/prosodia_semilla < pruebas/semilla/suma.prs > /tmp/suma && chmod +x /tmp/suma && /tmp/suma`
Expected: `42`.

- [ ] **Step 3: Documentar el subconjunto en `semilla/subconjunto.md`**

Copia la tabla anterior y el contrato de memoria/etiquetas/ABI de syscalls.

- [ ] **Step 4: Commit**

```bash
git add semilla construir pruebas/semilla
git commit -m "feat: add bootstrap seed and minimal verse subset"
```

---

### Task 3: Compilador etapa 0 y punto fijo

**Files:**
- Create: `compilador/etapa0.prs`, `pruebas/autohospedaje/verificar.sh`
- Modify: `construir`

**Interfaces:**
- Consumes: `binarios/prosodia_semilla` de Task 2.
- Produces: `binarios/etapa1`, `binarios/etapa2`, `binarios/etapa3`; `etapa2` y `etapa3` idénticos byte a byte. `construir` concatena los módulos de `compilador/` en orden fijo (`etapa0`, `lexer`, `gramatica`, `valores`, `semantica`, `ir`, `x86`, `elf`, `principal`) en `binarios/fuente.prs`; las tareas posteriores agregan su módulo antes de `principal`. Todo el compilador está escrito en el subconjunto de Task 2 y compila el lenguaje completo a ELF64.

- [ ] **Step 1: Escribir test de punto fijo**

`pruebas/autohospedaje/verificar.sh` ejecuta:

```sh
./construir
binarios/prosodia_semilla < binarios/fuente.prs > binarios/etapa1
chmod +x binarios/etapa1
binarios/etapa1 < binarios/fuente.prs > binarios/etapa2
chmod +x binarios/etapa2
binarios/etapa2 < binarios/fuente.prs > binarios/etapa3
cmp binarios/etapa2 binarios/etapa3
```

Falla con `AUTO_ERR` si algún paso falla.

- [ ] **Step 2: Implementar `compilador/etapa0.prs`**

En subconjunto de arranque: lee fuente de stdin hasta EOF, valida y traduce los 21 versos a ELF64 x86-64 estático con entry point ejecutable, memoria de la pila y syscalls directos. Usa solo versos de Task 2.

- [ ] **Step 3: Integrar en `construir` y verificar**

Run: `./construir && ./pruebas/autohospedaje/verificar.sh; echo $?`
Expected: `0`.

- [ ] **Step 4: Commit**

```bash
git add compilador/etapa0.prs construir pruebas/autohospedaje
git commit -m "feat: self-hosted stage-0 compiler with fixed point"
```

---

### Task 4: Lexer total y gramática composicional

**Files:**
- Create: `compilador/lexer.prs`, `compilador/gramatica.prs`, `lengua/gramatica.md`, `pruebas/gramatica/utf8.prs`, `pruebas/gramatica/vacio.prs`, `pruebas/gramatica/raro.prs`
- Modify: `construir`

**Interfaces:**
- Consumes: etapa 0 autohospedada de Task 3.
- Produces: `binarios/etapa2 analizar <archivo.prs>` imprime AST textual determinista: una línea por nodo `NODO <tipo> <inicio> <fin> <hijos>` y termina 0 siempre que el archivo exista. Funciones internas: `analizar(texto: Texto) -> Programa`, `componer(oracion: Palabras) -> Expresion`. `construir` deja `./prosodia` como copia de `binarios/etapa2`.

- [ ] **Step 1: Escribir tests de totalidad**

`vacio.prs` vacío → AST `PROGRAMA 0 0`. `utf8.prs` con bytes inválidos `0xff 0xfe` y un emoji → nodos `NOMINAL` con identidad propia. `raro.prs` con `"pero o sea aunque y."` → ningún error, AST con conectores y composición por defecto.

- [ ] **Step 2: Implementar lexer total y parser categorial**

El lexer nunca falla: bytes UTF-8 inválidos o tokens no españoles se convierten en `NOMINAL` con identidad FNV-1a de sus bytes. El parser asigna categorías y desempata en este orden: concordancia/tipo, orden y puntuación, izquierda-derecha. Documenta reglas exactas en `lengua/gramatica.md`.

- [ ] **Step 3: Verificar gramática**

Run: `./construir && ./probar`
Expected: exit `0`; los tres casos producen AST no vacío salvo el vacío, que produce `PROGRAMA 0 0`.

- [ ] **Step 4: Commit**

```bash
git add compilador/lexer.prs compilador/gramatica.prs lengua/gramatica.md pruebas/gramatica
git commit -m "feat: total lexer and compositional grammar"
```

---

### Task 5: Léxico base de 2000 palabras, léxicos temáticos y verificador

**Files:**
- Create: `lengua/base.tsv`, `lengua/mar.tsv`, `herramientas/verificar_lexico.c`, `pruebas/lexico/precedencia.prs`, `pruebas/lexico/desconocida.prs`
- Modify: `construir`, `probar`, `compilador/lexer.prs`

**Interfaces:**
- Consumes: lexer de Task 4.
- Produces: formato TSV `forma\tcategoria\toperacion\tparametro\tidentidad`; `binarios/verificar_lexico <tsv>...` exit 0 si todas las entradas tienen descriptor `(operacion,parametro)` único por léxico y no hay formas duplicadas, exit 1 con línea `LEX_ERR <motivo>`. `./prosodia analizar --lexico <tsv> <archivo.prs>` aplica léxicos en orden; el último gana. (En este punto `./prosodia` es la copia de `binarios/etapa2` que deja `construir`.)

- [ ] **Step 1: Escribir `base.tsv` con exactamente 2000 formas**

Incluye obligatoriamente conectores (`y`, `o`, `o sea`, `pero`, `aunque`), verbos de definición (`crear`, `llamar`, `decir`, `invocar`), pronombres de persona, numerales y vocabulario frecuente. Cada fila con operación y parámetro propios: si dos palabras parecen sinónimas, distinta operación o parámetro de matiz.

- [ ] **Step 2: Implementar verificador y test**

Run: `./construir && binarios/verificar_lexico lengua/base.tsv lengua/mar.tsv`
Expected: exit `0`. Añadir caso negativo temporal con descriptor repetido → exit `1` y `LEX_ERR`.

- [ ] **Step 3: Probar precedencia y palabra desconocida**

`precedencia.prs` importa `mar.tsv` y define una palabra que también existe en base: gana la definición explícita del poema. `desconocida.prs` con `"xilofonizante"` produce `NOMINAL` con identidad estable.

- [ ] **Step 4: Commit**

```bash
git add lengua herramientas/verificar_lexico.c pruebas/lexico construir probar compilador/lexer.prs
git commit -m "feat: manual 2000-word lexicon and unique descriptor checker"
```

---

### Task 6: Valores dinámicos, semántica total y runtime mínimo

**Files:**
- Create: `runtime/abl.h`, `runtime/nucleo.c`, `compilador/valores.prs`, `pruebas/semantica/cero.prs`, `pruebas/semantica/rango.prs`, `pruebas/semantica/recursion.prs`
- Modify: `construir`

**Interfaces:**
- Consumes: lexer y léxico de Tasks 4-5.
- Produces: ABI `runtime/abl.h` con `rt_escribir`, `rt_leer`, `rt_abrir`, `rt_cerrar`, `rt_leer_archivo`, `rt_escribir_archivo`, `rt_memoria`, `rt_salir`; `runtime/abl.bin` con cabecera `ABL1` embebible en ELF. Valores etiquetados de 64 bits: entero, decimal, texto, lista, mapa, función, nominal. Tabla total: división/módulo por cero = 0; índice fuera de rango = valor por defecto del tipo; desborde entero envuelve módulo 2^64; pila/recursión/memoria agotadas = resultado por defecto sin abortar.

- [ ] **Step 1: Escribir tests de semántica total**

`cero.prs` divide por cero y compara con 0. `rango.prs` accede índice 999 de lista vacía y recibe valor neutro. `recursion.prs` declara función recursiva infinita; al agotar límite devuelve 0 y el proceso termina con código 0.

- [ ] **Step 2: Implementar runtime C11 freestanding y blob `ABL1`**

Compilar con `-std=c11 -Os -nostdlib -static -ffreestanding -fno-stack-protector -no-pie -Wl,-z,noexecstack`. `construir` genera `runtime/abl.bin` determinista.

- [ ] **Step 3: Implementar operaciones totales en `compilador/valores.prs`**

Tabla de coerción y resultado para cada par de etiquetas; sin abortos.

- [ ] **Step 4: Verificar**

Run: `./construir && ./probar`
Expected: exit `0`; los tres programas terminan con código 0 y valores esperados.

- [ ] **Step 5: Commit**

```bash
git add runtime compilador/valores.prs pruebas/semantica construir
git commit -m "feat: dynamic values, total semantics and minimal runtime"
```

---

### Task 7: Composición semántica, conjugación, conectores y definiciones

**Files:**
- Create: `compilador/semantica.prs`, `compilador/ir.prs`, `pruebas/lenguaje/conjugacion.prs`, `pruebas/lenguaje/conectores.prs`, `pruebas/lenguaje/definiciones.prs`
- Modify: `compilador/gramatica.prs`, `compilador/lexer.prs`, `lengua/gramatica.md`

**Interfaces:**
- Consumes: AST de Task 4, léxico de Task 5, valores de Task 6.
- Produces: `resolver(programa: Programa, lexico: Lexico) -> Ir`; IR textual `IR1` con una instrucción por línea (`NACE`, `GUARDA`, `LLAMA`, `INVOCA`, `DECIR`, `SUMA`, `RESTA`, `MULTIPLICA`, `DIVIDE`, `SALTA`, `SALTA_SI_CERO`, `BUCLE`, `SALIDA`, `ENTRADA`, `PARA`). `./prosodia analizar --ir <archivo.prs>` imprime IR.

- [ ] **Step 1: Escribir tests de conjugación y ámbito**

`conjugacion.prs` usa 1ª persona para variable propia, 2ª para leer entrada y 3ª para valor de mundo. Verifica que las tres formas producen operaciones distintas en IR. Tiempo/modo/aspecto: presente ejecuta, pretérito fija, futuro difiere, indicativo calcula, subjuntivo define, imperativo emite, perfectivo termina, imperfectivo bucla.

- [ ] **Step 2: Escribir tests de conectores**

`conectores.prs` ejercita `y` (encadena/suma), `o` (alternativa), `o sea` (alias), `pero` (else/resta), `aunque` (bucle/guarda negada) y verifica IR y resultado.

- [ ] **Step 3: Escribir tests de definiciones y referencias**

`definiciones.prs`: `crear` instancia y liga; `llamar` invoca función existente; `decir` declara/emite texto; `invocar` en subjuntivo/futuro declara función y en indicativo la ejecuta; mención posterior referencia el mismo ligado; `o sea` renombra; nombre no ligado crea nominal nuevo. Verifica alcance por persona y sombra local→global.

- [ ] **Step 4: Implementar resolución e IR y verificar**

Run: `./construir && ./probar`
Expected: exit `0`.

- [ ] **Step 5: Commit**

```bash
git add compilador/semantica.prs compilador/ir.prs pruebas/lenguaje
git commit -m "feat: compositional semantics, conjugation and connectors"
```

---

### Task 8: Backend ELF64 directo y CLI autohospedada

**Files:**
- Create: `compilador/x86.prs`, `compilador/elf.prs`, `compilador/principal.prs`, `pruebas/backend/elf.prs`
- Modify: `construir`, `README.md`

**Interfaces:**
- Consumes: IR de Task 7, blob `runtime/abl.bin` de Task 6.
- Produces: `./prosodia` (copia instalada de etapa 2) con comandos:
  - `./prosodia compilar <archivo.prs> -o <binario>`
  - `./prosodia ejecutar <archivo.prs> [-- entrada]`
  - `./prosodia analizar [--ir] [--lexico tsv] <archivo.prs>`
  - `./prosodia version`
  Emite ELF64 estático con cabecera, secciones `LOAD`, entry y blob `ABL1`; exit 0 en compilación.

- [ ] **Step 1: Escribir test de backend**

`elf.prs` programa mínimo que sale con código 0. Compilar y verificar: primeros 4 bytes `0x7f 'E' 'L' 'F'`, clase 64, máquina x86-64, tipo EXEC, ejecución exit 0. Compilar dos veces la misma fuente: `cmp` idéntico (determinismo).

- [ ] **Step 2: Implementar emisor x86-64 y ensamblador de ELF**

Generar código de cada instrucción IR, prólogo/epílogo, pila de valores etiquetados, llamadas a `runtime/abl.bin` por dirección fija embebida. Sin GCC ni `as` en tiempo de compilación de usuario.

- [ ] **Step 3: Implementar CLI en Prosodia y autohospedarla**

`principal.prs` escrito en Prosodia; `construir` ejecuta la cadena etapa0→etapa1→etapa2 y deja `./prosodia`. Verificar punto fijo y `./prosodia version`.

- [ ] **Step 4: Verificar backend y CLI**

Run: `./construir && ./probar && ./prosodia version`
Expected: exit `0`; versión impresa.

- [ ] **Step 5: Commit**

```bash
git add compilador/x86.prs compilador/elf.prs compilador/principal.prs pruebas/backend construir README.md
git commit -m "feat: direct ELF64 backend and self-hosted CLI"
```

---

### Task 9: Calculadora y arte ASCII de punta a punta

**Files:**
- Create: `ejemplos/calculadora.prs`, `ejemplos/ascii.prs`, `pruebas/aplicaciones/calculadora.sh`, `pruebas/aplicaciones/ascii.sh`
- Modify: `probar`, `README.md`

**Interfaces:**
- Consumes: `./prosodia ejecutar` de Task 8.
- Produces: dos programas `.prs` que demuestran el lenguaje completo en terminal.

- [ ] **Step 1: Escribir test de calculadora**

`calculadora.sh` alimenta por stdin `7 + 5\n` y espera `12\n`; alimenta `9 / 0\n` y espera `0\n`; alimenta `20 - 3\n` y `6 * 7\n` y espera `17\n` y `42\n`. Exit 0.

- [ ] **Step 2: Escribir test de arte ASCII**

`ascii.sh` ejecuta `ejemplos/ascii.prs` con entrada `4` y espera un rombo ASCII de 7 filas:

```text
   *
  ***
 *****
*******
 *****
  ***
   *
```

- [ ] **Step 3: Escribir ambos poemas en Prosodia**

Usar léxico base, conjugación, conectores y definiciones; sin sintaxis de código, solo palabras en español con puntuación de poema.

- [ ] **Step 4: Verificar aplicaciones**

Run: `./construir && ./probar && ./prosodia ejecutar ejemplos/ascii.prs`
Expected: exit `0`; salida ASCII correcta.

- [ ] **Step 5: Commit**

```bash
git add ejemplos/calculadora.prs ejemplos/ascii.prs pruebas/aplicaciones probar README.md
git commit -m "feat: calculator and ASCII art programs in Prosodia"
```

---

### Task 10: Verificación total, determinismo y rendimiento básico

**Files:**
- Create: `herramientas/verificar.sh`, `pruebas/totalidad/*.prs`, `pruebas/determinismo/*.sha256`
- Modify: `probar`, `AGENTS.md`

**Interfaces:**
- Consumes: todo lo anterior.
- Produces: `./herramientas/verificar.sh` exit 0 con build, pruebas, punto fijo, determinismo, verificación léxica, casos de totalidad y no-aborto; `./probar` corre toda la suite.

- [ ] **Step 1: Agregar casos de totalidad**

Archivo con bytes inválidos, emoji, número suelto, puntuación suelta, palabra inexistente, poema vacío y verso sin estructura: todos compilan y ejecutan sin abortar (código 0 o código definido por el programa). Archivo con división por cero, índice fuera de rango, recursión profunda y bucle acotado gigante: terminan con resultado definido.

- [ ] **Step 2: Agregar determinismo de binarios y fijar SHA-256**

Compilar `ejemplos/calculadora.prs` y `ejemplos/ascii.prs` dos veces y comparar bytes; fijar `pruebas/determinismo/calculadora.sha256` y `ascii.sha256` solo después de verificar con `./construir`.

- [ ] **Step 3: Implementar `herramientas/verificar.sh`**

Ejecuta `./construir`, `./probar`, `pruebas/autohospedaje/verificar.sh`, `binarios/verificar_lexico`, hashes de determinismo y medición simple con `time` de compilación de calculadora y ascii (sin umbral todavía, solo registro).

- [ ] **Step 4: Verificar todo**

Run: `./herramientas/verificar.sh; echo $?`
Expected: `0`.

- [ ] **Step 5: Commit**

```bash
git add herramientas/verificar.sh pruebas/totalidad pruebas/determinismo probar AGENTS.md
git commit -m "test: add totality, determinism and verification pipeline"
```
