# Prosodia: lenguaje total en español poético compilado a nativo

## Intent

Convertir Prosodia en un lenguaje de programación general, expresado con poesía en español, que compila a binarios ELF64 nativos rápidos y capaces de ejecutar cualquier programa: una calculadora, arte ASCII, escenas 2D y 3D, sonido, juegos y un FPS jugable tipo Doom. Toda palabra del poema significa algo, todo poema compila y todo programa corre sin abortar. No hay escenas, dibujos ni sonidos prefijados en el compilador ni en el runtime.

La motivación del operador: dejar atrás el intérprete heurístico y el motor audiovisual fijo, y reestructurar todo desde cero como lenguaje real. El híbrido elegido es texto libre en español con gramática composicional: sustantivos, verbos conjugados y conectores poéticos (`y`, `o`, `o sea`, `pero`, `aunque`) con semántica exacta y única.

## Goals

- Lenguaje Turing completo, de propósito general, cuya fuente es un poema en español.
- Toda palabra tiene una única función semántica; no hay dos palabras equivalentes.
- Léxico base de las 2000 palabras más frecuentes del español, curado a mano, más morfología productiva para palabras nuevas y versos de definición.
- Léxicos temáticos importables y combinables.
- Gramática total: toda secuencia de palabras recibe una única estructura; nunca hay error de sintaxis.
- Semántica total: nunca hay aborto por datos; división por cero, índices fuera de rango y desbordes tienen resultado definido.
- Compilador autohospedado desde el primer día, con semilla mínima y punto fijo reproducible.
- Backend ELF64 x86-64 directo, sin transpilar a C ni VM intermedia.
- Runtime mínimo de primitivas; biblioteca estándar escrita en Prosodia.
- Primer hito: calculadora y arte ASCII. Luego 2D, 3D, sonido, juego y FPS tipo Doom.

## Non-goals

- Compatibilidad con el intérprete heurístico actual, sus poemas o su formato de plan.
- Transpilar a C y compilar con GCC.
- Bytecode con VM y JIT como backend principal.
- Motor audiovisual generativo prefijado o biblioteca de figuras/sonidos incorporada.
- GUI o IDE de edición en esta etapa.
- Multiplataforma; solo Linux x86-64.
- Python en cualquier parte del proyecto.

## Anti-goals

- Un lenguaje donde algunas palabras son relleno sin significado.
- Errores de compilación o de ejecución por entradas raras, tipos inesperados o versos mal formados.
- Dos palabras que hagan exactamente lo mismo.
- Lógica de dibujo, sonido o juego escondida en C.
- Decisiones no deterministas (reloj de pared, azar no sembrado, punteros) en las rutas del lenguaje.

## Constraints

- Linux x86-64; C11 para runtime y semilla; GNU `as`/`ld`; `sh`; SDL2 opcional.
- Sin Python.
- Compilación determinista: misma fuente y mismas entradas producen los mismos bytes.
- Autohospedaje: el compilador final es un programa Prosodia que se compila a sí mismo y converge a un punto fijo byte a byte.
- Código, diagnósticos y documentación en español.
- Reescritura desde cero: no se conserva el núcleo de 63 versos, el intérprete heurístico ni el motor de escena.

## Approaches

1. **Semilla mínima + compilador autohospedado + backend ELF64 directo (elegida).** Una semilla en ensamblador y C11 arranca un compilador escrito en un subconjunto poético de Prosodia con variables nombradas, memoria de bytes, funciones, control de flujo y textos; ese compilador emite ELF64 nativo y se compila a sí mismo hasta punto fijo. La etapa 1 corre sobre la semilla; las etapas 2 y 3 son ELF64 nativos idénticos byte a byte. Cumple autohospedaje desde el día uno y velocidad nativa.
2. **Bootstrap en C11 y autohospedaje posterior.** Más rápido para la primera versión, pero contradice la decisión de autohospedaje desde el día uno.
3. **Compilador a C.** Rápido de construir y veloz, pero deja runtime y generación visual en C y contradice el backend nativo directo.
4. **Bytecode con VM y JIT.** Más fácil de portar, pero introduce intérprete y no es el backend directo pedido.

## Decisiones tomadas

### 1. Significado total y único

Toda palabra de un poema significa algo y tiene una única lectura. La composición sigue una gramática categorial fija: cada palabra es una función tipada y la oración se combina por aplicación y reglas de combinación. Si una palabra no está en el léxico base, recibe significado por morfología y puede precisarse con un verso de definición. No existen palabras ignoradas ni relleno.

### 2. Léxico, morfología y definiciones

- **Léxico base:** tabla manual de las 2000 palabras más frecuentes del español. Cada entrada fija categoría, operación y parámetros propios. Un verificador rechaza dos entradas con el mismo descriptor semántico: no hay sinónimos equivalentes.
- **Morfología productiva:** raíz, conjugación, número, género y derivación (diminutivos, aumentativos, prefijos, sufijos) producen operaciones sistemáticas para palabras fuera del léxico base. La identidad de la palabra forma parte del descriptor, así dos palabras de la misma familia no colisionan.
- **Definiciones en el poema:** los verbos de definición y las construcciones de renombre o alias otorgan significado explícito a palabras nuevas.
- **Léxicos temáticos:** archivos importables y combinables por tema o registro (mar, fuego, cuerpo, guerra, cosmos, etc.). Si dos léxicos definen la misma palabra, decide la definición del poema o el orden de importación declarado. Un léxico puede sobrescribir el léxico base.
- **Persona verbal = ámbito de acción:**
  - 1ª persona (`yo`, `nosotros`): programa y estado propio.
  - 2ª persona (`tú`, `vos`, `ustedes`): entorno: usuario, teclado, archivos, pantalla.
  - 3ª persona (`él`, `ella`, `ellos`): mundo de datos: valores, escena, objetos.
- **Tiempo, modo y aspecto:**
  - Presente: ejecuta ahora. Pretérito: valor fijado o guardado. Futuro: expresión diferida, evaluada al invocarla.
  - Indicativo: cálculo puro. Subjuntivo: define comportamiento (función, regla, condición). Imperativo: efecto sobre el entorno (cantar, dibujar, escuchar, pedir).
  - Perfectivo: operación que termina. Imperfectivo: bucle o animación continua.
- **Número:** singular = valor escalar u objeto individual; plural = colección. Género y concordancia forman parte de la identidad y de la composición.

### 3. Conectores

Cada conector es un combinador único con sobrecarga determinista por contexto (tipos y posición):

- `y`: encadena acciones o forma pares/colecciones; en contexto numérico suma.
- `o`: bifurada o elige alternativa.
- `o sea`: define, renombra o convierte un nombre en otro.
- `pero`: ejecuta lo primero y luego corrige: excepción, `else` o resta.
- `aunque`: repite o insiste pese a la condición: bucle/while o guarda negada.

El desempate de sobrecarga es fijo y nunca ambiguo: primero concordancia y tipo, luego posición y puntuación, luego la regla por defecto.

### 4. Verbos de definición

- `crear`: instancia un valor nuevo y lo deja vivo (variable, objeto, entidad).
- `llamar`: invoca una función existente.
- `decir`: declara o imprime texto/constante.
- `invocar`: declara una función nueva (y en indicativo puede ejecutarla según el léxico).

Cada verbo tiene conjugación propia con persona, tiempo, modo y aspecto. No hay dos verbos con la misma operación.

### 5. Gramática total

Cada oración o verso compone una expresión. El punto y el salto de verso encadenan; los conectores combinan expresiones. Toda secuencia de palabras en español recibe una única estructura por reglas de adjunción en este orden:

1. Concordancia y compatibilidad de tipos.
2. Orden de palabras y puntuación.
3. Composición izquierda-derecha por defecto.

Nunca existe error de sintaxis. Un verso raro ejecuta la interpretación definida por esas reglas.

### 6. Flujo de ejecución

- El poema corre de arriba hacia abajo.
- Indicativo e imperativo hacen efecto en orden.
- Subjuntivo y futuro definen funciones, reglas o valores diferidos y no corren hasta ser llamados con `llamar`.
- No hay función principal obligatoria.
- Un juego es un poema cuyo tramo final es un bucle imperfectivo.

### 7. Valores y semántica total

- Valores dinámicos etiquetados de 64 bits: entero, decimal, texto, lista, mapa, función, imagen, sonido y los tipos de entorno que exponga el runtime.
- Las operaciones se adaptan al tipo en ejecución y siempre producen un resultado definido.
- División por cero da cero. Índice fuera de rango da valor por defecto o envuelve según operación. Desborde se define módulo o saturación. Memoria y cadenas se manejan con límites seguros.
- Los bucles infinitos están permitidos. El proceso no aborta por datos ni por entradas raras.

### 8. Runtime mínimo y biblioteca estándar

Runtime en C11, con SDL2 opcional solo para ventana, entrada y audio. Primas expuestas:

- Memoria y syscalls.
- Aritmética de máquina y texto UTF-8.
- Archivos y argumentos.
- Tiempo monótono y azar sembrado explícitamente.
- Framebuffer: abrir ventana y escribir píxeles.
- Eventos de teclado y ratón.
- Muestras de audio PCM.

Todo lo demás se escribe en Prosodia: vectores, matrices, sprites, fuente ASCII, síntesis sonora, física, render 2D/3D y lógica de juego. Sin SDL2, los programas sin gráficos compilan y corren igual.

### 9. Compilador y construcción

- Autohospedado desde el día uno.
- Semilla mínima en ensamblador que arranca el compilador escrito en el subconjunto inicial de Prosodia.
- Conjunto de binarios: etapa 0 (semilla), etapa 1 (compilador compilado por semilla), etapa 2 (compilado por etapa 1), etapa 3 (compilado por etapa 2). Etapas 2 y 3 idénticas byte a byte.
- Backend ELF64 x86-64 directo y estático.
- Sin transpilación a C ni VM.
- Representación intermedia y asignación de registros son decisión del constructor; deben permitir optimización real y compilación rápida.

### 10. Plataforma

Linux x86-64. Runtime C11 con SDL2 opcional. El compilador y la biblioteca estándar viven en Prosodia.

### 11. Resoluciones de la revisión de diseño

- **Análisis estático de estructura, valores dinámicos en ejecución.** El analizador asigna a cada palabra una categoría categorial y resuelve la única estructura de la oración en compilación usando concordancia y compatibilidad de categorías, con las reglas de desempate de §5. Esa compatibilidad nunca rechaza un verso: si falla, cae a la regla siguiente. Los valores que circulan en ejecución son dinámicos y etiquetados (§7). No hay verificador de tipos que impida compilar.
- **Sinónimos en el léxico base.** Las 2000 entradas se curan de a una: cada palabra recibe un matiz, parámetro o efecto propio aunque su glosa parezca cercana a otra. El verificador de unicidad compara el descriptor semántico completo, no la glosa. Si dos entradas quedan iguales, el léxico no compila; se corrige el matiz, no se recorta la palabra.
- **Definir, declarar e invocar.** `invocar` en subjuntivo o futuro declara una función nombrada; en indicativo la ejecuta. `llamar` siempre invoca o aplica una función existente. `decir` en subjuntivo declara una constante o texto nombrado, en imperativo lo emite y en indicativo lo declara y muestra. `crear` en indicativo instancia y liga un valor nuevo. El subjuntivo y el futuro son la marca general de definición diferida; los verbos de §4 son sus formas específicas y no se solapan porque cada uno fija qué clase de cosa define o invoca.
- **Nombres y referencias.** Un sustantivo ligado (por `crear`, por definición o por `o sea`) queda ligado en el ámbito de su persona verbal y en el ámbito léxico donde se declaró. Mencionar de nuevo el mismo nombre en el mismo ámbito referencia ese valor o función. `o sea` crea un alias o renombra en el ámbito actual sin destruir el original. Los nombres se resuelven de lo local a lo global; si un nombre no está ligado, se crea un valor nominal nuevo y queda ligado en el ámbito actual. No hay paso de referencia por puntero ni índice posicional.
- **Totalidad del texto.** El lexer acepta cualquier secuencia de bytes. Español válido se analiza con léxico y morfología. Números, signos y conectores siguen sus reglas. Una raíz desconocida, un extranjerismo, un emoji o UTF-8 inválido se convierte en un valor nominal con identidad única derivada de sus bytes; nunca es error ni se descarta. Todo texto no vacío, y también el vacío como programa neutro, compila.
- **Agotamiento de recursos.** La promesa de no abortar cubre también memoria, pila y recursión: el runtime fija límites seguros y deterministas; al alcanzarlos, la operación devuelve el resultado por defecto definido para su tipo (colección vacía, valor neutro o último estado válido) sin terminar el proceso. Los límites son parte del contrato y se prueban.
- **Importación de léxicos.** Un poema declara sus léxicos con una oración de importación en la cabecera (`Importa el léxico del mar.`). El orden del fuente fija la precedencia: el último léxico importado gana ante conflicto, salvo que el poema defina la palabra explícitamente. El invocador puede anteponer léxicos por línea de órdenes; esos van antes de los del fuente. Un léxico temático puede sobrescribir el base. Todo el conjunto forma una única entrada de compilación determinista que se registra en la huella del binario.

### 12. Hitos

0. Semilla, subconjunto inicial autohospedado, punto fijo y pruebas básicas.
1. Calculadora en terminal y arte ASCII: valores, texto, aritmética, bucles, funciones, definiciones, entrada/salida. Cierra el núcleo del lenguaje.
2. 2D: framebuffer, eventos, tiempo, audio PCM y un juego 2D de demostración.
3. 3D y síntesis de sonido en biblioteca Prosodia.
4. FPS jugable tipo Doom con assets y lógica escritos en Prosodia.

## Arquitectura preliminar

- `semilla/`: ensamblador semilla y plantilla de arranque que genera la etapa 0.
- `compilador/`: fuentes Prosodia del compilador, en orden de etapas.
- `lengua/`: léxico base, léxicos temáticos, reglas morfológicas y gramática total.
- `biblioteca/`: biblioteca estándar y módulos gráficos/sonoros/juego en Prosodia.
- `runtime/`: runtime C11 mínimo y ABI de primitivas.
- `ejemplos/`: calculadora, arte ASCII, escenas y juegos.
- `pruebas/`: casos de gramática total, semántica total, determinismo, autohospedaje y rendimiento.

## Qué queda al constructor

- Formato exacto de la tabla manual de las 2000 palabras y del verificador de unicidad semántica.
- Catálogo completo de operaciones primitivas del léxico y de la morfología derivacional.
- Gramática categorial concreta, reglas exactas de desempate y tabla de análisis total.
- Representación intermedia, asignación de registros, convención de llamadas y formato del ELF generado.
- Diseño de memoria del runtime (gestión segura, determinista y acotada) y ABI de primitivas.
- Diseño de la semilla mínima y del subconjunto inicial que permite autohospedarse.
- Formato de archivo de léxico temático, sintaxis exacta de la importación y su verificación.
- Cronograma detallado de los hitos.

## Validación y criterios de éxito

- Cualquier texto no vacío compila sin errores de sintaxis.
- Una palabra nunca cambia de interpretación según el contexto de forma no determinista.
- Dos palabras del léxico nunca comparten descriptor semántico.
- Un programa puede dividir por cero o salirse de rango sin abortar y con resultado estable.
- Etapas 2 y 3 del compilador idénticas byte a byte.
- Calculadora y arte ASCII ejecutan correctamente desde un `.prs`.
- Un juego 2D y una escena 3D usan solo primitivas del runtime y biblioteca Prosodia, sin lógica prefijada en C.
- Pruebas de determinismo sobre el mismo poema y las mismas entradas.

## Riesgos

- La tabla manual de 2000 palabras es grande; necesita un formato verificable y una prueba de unicidad.
- La gramática total puede producir interpretaciones inesperadas en versos raros; las reglas de desempate deben documentarse como contrato.
- La semántica total de todos los operadores exige definir cada caso borde antes de optimizar.
- Autohospedaje desde el día uno alarga el primer hito; el subconjunto inicial debe ser lo más chico posible que permita compilar el compilador.
- Lograr un FPS tipo Doom exige rendimiento real: backend nativo rápido, biblioteca y modelo de datos deben validarse con benchmarks desde el hito 2.

## Fuentes de investigación

- Montague, R. (1970). *Universal Grammar*. Theoria 36, 373–398. https://plato.stanford.edu/entries/montague-semantics/
- Montague, R. (1970). *English as a Formal Language*.
- Montague, R. (1973). *The Proper Treatment of Quantification in Ordinary English*.
- Lambek, J. (1958). *The Mathematics of Sentence Structure*. American Mathematical Monthly 65, 154–170. https://plato.stanford.edu/entries/typelogical-grammar
- Lambek, J. (1961). *On the Calculus of Syntactic Types*.
- Steedman, M. (2000). *The Syntactic Process*. MIT Press. https://homepages.inf.ed.ac.uk/steedman/papers/ccg/esslli24.pdf
- Coecke, B., Sadrzadeh, M., Clark, S. (2010). *Mathematical Foundations for a Compositional Distributional Model of Meaning*. https://www.cs.ox.ac.uk/people/bob.coecke/DMM_Daphne.pdf
- Grefenstette, E., Sadrzadeh, M. (2015). *Concrete Models and Empirical Evaluations for the Categorical Compositional Distributional Model of Meaning*. https://aclanthology.org/J15-1004.pdf
- Mitchell, J., Lapata, M. (2010). *Composition in Distributional Models of Semantics*. Cognitive Science. https://dscomp2019.github.io/papers/Mitchell_et_al-2010-Composition.pdf
- Goldberg, A. E. (1995). *A Construction Grammar Approach to Argument Structure*. University of Chicago Press.
- Fillmore, C. J. (1968). *The Case for Case*.
- Fillmore, C. J. (1982). *Frame Semantics*.
- Boas, H. C. (2021). *Construction Grammar and Frame Semantics*. https://sites.la.utexas.edu/hcb/files/2021/07/Boas-CxG-and-FS-2021-DRAFT.pdf
- Fuchs, N. E., Schwertel, U. (2006). *Attempto Controlled English Meets the Challenges of Knowledge Representation, Reasoning, Interoperability, User Interfaces*. https://cdn.aaai.org/FLAIRS/2006/Flairs06-131.pdf
- Fuchs, N. E. et al. (1996). *Attempto — From Specifications in Controlled Natural Language towards Executable Specifications*. https://arxiv.org/abs/cmp-lg/9603004
- Pane, J. F., Myers, B. A., et al. (1996). *Usability Issues in the Design of Novice Programming Systems*.
- Myers, B. A., Pane, J. F., Ko, A. (2004). *Natural Programming Languages and Environments*. https://www.cs.cmu.edu/~NatProg/papers/Myers2004NaturalProgramming.pdf
- Lieberman, H., Liu, H. (2006). *Feasibility Studies for Programming in Natural Language*. https://starheartsong.com/papers/pdf/EUD2006-FeasibilityNLP.pdf
- Turner, D. A. (2004). *Total Functional Programming*. Journal of Universal Computer Science. https://plv.mpi-sws.org/plerg/papers/turner-total-fp-2up.pdf
- Lambek, J. (1972/1980). *From Lambda Calculus to Cartesian Closed Categories* / Curry–Howard–Lambek correspondence. https://en.wikipedia.org/wiki/Curry%E2%80%93Howard_correspondence
- Futamura, Y. (1971). *Partial Evaluation of Computation Process — An Approach to a Compiler-Compiler*.
- Jones, N. D., Gomard, C. K., Sestoft, P. (1993). *Partial Evaluation and Automatic Program Generation*. https://www.cs.utexas.edu/~novak/jonesgomardsestoft.pdf
- Turchin, V. (1986). *The Concept of a Supercompiler*.
- Chaitin, G. J. (1982). *Register Allocation and Spilling via Graph Coloring*. https://www-file.huawei.com/admin/asset/v1/pro/view/a4999ca41b584ec1b9da65fab98d87d6.pdf
- Braun, M. et al. (2007). *Register Allocation for Programs in SSA-Form*. https://compilers.cs.uni-saarland.de/papers/ra_ssa.pdf
- Piantadosi, S. T. et al. (2011). *Word Lengths Are Optimized for Efficient Communication*. PNAS. https://www.pnas.org/doi/10.1073/pnas.1012551108
- Piantadosi, S. T. (2014). *Zipf's Word Frequency Law in Natural Language: A Critical Review and Future Directions*. https://colala.berkeley.edu/papers/piantadosi2014zipfs.pdf
- Inflexión (2026). Esolang wiki, español rioplatense morfológico. https://esolangs.org/wiki/Inflexi%C3%B3n
- Rockstar. Esolang wiki. https://esolangs.org/wiki/Rockstar
- Brainfuck. Wikipedia. https://en.wikipedia.org/wiki/Brainfuck
- Temkin, D. (2018). *Esopo: Turing Complete Poetry*. https://esoteric.codes/blog/esopo-turing-complete-poetry
