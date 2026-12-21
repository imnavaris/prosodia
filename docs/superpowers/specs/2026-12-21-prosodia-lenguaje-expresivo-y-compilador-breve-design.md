# Prosodia: lenguaje expresivo y compilador breve

## Intent

Hacer que un poema en español diga mucho en pocas líneas y que su compilador autohospedado sea corto. La superficie actual es una máquina de pila disfrazada: cada verso ejecuta una instrucción y una asignación ocupa varias líneas. Este diseño reemplaza esa superficie por un núcleo expresivo con sintaxis poética, figuras definibles por el usuario y un compilador escrito como tabla de reglas en el mismo lenguaje.

La motivación del operador: no quiere escribir más de mil líneas para un compilador autohospedado ni programas largos que suenan a instrucciones de computadora. Quiere aprovechar semántica, sintaxis y figuras literarias para que un programa complejo quepa en pocas líneas de poesía.

## Goals

- Programas complejos en pocas líneas: expresiones, ligaduras, condición, recorrido, repetición, coros, libros, cantos, ecos y figuras.
- Toda frase y expresión suena a español poético, no a instrucción de computadora.
- Semántica total y determinista: cualquier byte compila, ninguna entrada aborta, división por cero da cero, índices inválidos dan neutro.
- Compilador autohospedado breve, en el mismo lenguaje poético, con punto fijo real `etapa2 == etapa3`.
- Cada palabra tiene una única función; conjugaciones y figuras distintas hacen cosas distintas.
- Calculadora y arte ASCII reescritos en pocas líneas como prueba de expresión.
- Sin Python, sin términos ingleses en Prosodia, sin comentarios nuevos en el código.

## Non-goals

- Backend ELF64 nativo directo (sin VM semilla) en este incremento. El punto fijo de este incremento se verifica sobre ELF con bytecode de semilla embebido. El generador nativo directo queda para el incremento siguiente.
- Compatibilidad con la superficie de pila actual ni con `compilador/fuente.prs` de mil líneas.
- 2D, 3D, sonido y juego en este incremento.
- Sintaxis de lenguaje natural libre sin forma fija: la superficie es poética pero tiene formas exactas y totales.

## Anti-goals

- Volver a un verso por instrucción de máquina.
- Nombres técnicos ni verbos que suenen a computadora (`variable`, `función`, `lista`, `imprimir`, `byte`, `op`).
- Figuras que sean solo sinónimos del mismo opcode.
- Compilador que dependa en tiempo de ejecución de C, Python o scripts externos.

## Approaches considered

1. **Núcleo expresivo + hechizos (elegida).** Expresiones poéticas, control poético, colecciones y texto, funciones (`eco`) y figuras expandibles (`hechizo`). El compilador es una tabla corta de reglas sobre versos. Da programas cortos y compilador corto; exige reescribir la etapa 0 en C y escribir el compilador poético.
2. **Solo expansores poéticos.** Estrofas con parámetros que se expanden a versos de pila. Compilador mínimo, pero la semántica queda repartida en expansiones y los programas siguen siendo pila al final.
3. **Primitivas ricas en el runtime C.** Más operaciones en C y superficie mínima. Acorta programas pero engorda la semilla y saca lógica del lenguaje.
4. **Solo núcleo sin hechizos.** Expresivo pero sin figuras definibles por el usuario; el compilador no puede reducir sus reglas con el propio lenguaje.

Se elige 1 combinando lo mejor de 2: el núcleo da semántica real y los hechizos dan concisión poética.

## Superficie poética

Cada verso es una oración. Un bloque es una estrofa: un verso que termina en `:` abre una estrofa y los versos indentados que siguen le pertenecen. La indentación es significante solo dentro de una estrofa; fuera de ella se ignora. Línea vacía separa estrofas.

No hay cifras en la fuente. Todo número se escribe en letras (`nueve`, `diez`, `cuarenta y dos`, `cero` o `nada`).

### Valores y expresiones

| Forma poética | Valor |
| --- | --- |
| `el número cuarenta y dos` | número escrito en letras |
| `la nada` | número cero |
| `la voz «hola»` | voz (texto) |
| `el signo «luna»` | signo nombrado por su voz (su huella de octeto) |
| `lo que escucho` | próxima cifra de la entrada |
| `lo que descifro` | próximo signo de la entrada |
| `la voz del aliento` | toda la entrada restante como voz |
| un nombre ligado | valor ligado a ese nombre |
| un nombre no ligado | nominal nuevo con identidad por sus octetos |
| `el abrazo de un tesoro con otro tesoro` | lo que ambos reúnen en uno |
| `lo que queda de un tesoro sin otro tesoro` | lo que sobrevive al despojo |
| `un tesoro repetido otro tesoro veces` | lo que nace de repetir la magnitud |
| `un tesoro repartido entre otro tesoro` | la parte que toca a cada uno; repartir entre la nada da nada |
| `el resto que deja un tesoro al repartirse entre otro tesoro` | lo que sobra del reparto; repartir entre la nada da nada |
| `un tesoro frente a otro tesoro` | comparación: antes, igual o después |
| `un tesoro es otro tesoro` | cierto si son lo mismo, si no nada |
| `un tesoro no es otro tesoro` | cierto si difieren, si no nada |
| `la longitud de una voz` | cuenta de octetos de la voz |
| `una voz nace en otra voz` | cierto si la segunda abre la primera |
| `lo que queda de una voz tras otra voz` | resto después del comienzo; vacío si no abre |
| `el trozo de una voz desde un origen hasta un final` | trozo de la voz |
| `la cifra que guarda una voz` | número decimal inicial de la voz; la nada si no hay |
| `una voz seguida de otra voz` | voces unidas en una sola |
| `el coro vacío` | colección vacía |
| `el coro de un tesoro, otro tesoro y aquel tesoro` | colección con esos valores |
| `el tesoro que habita en un coro en el lugar de un número` | valor del coro o de la voz; fuera de rango da neutro |
| `la cuenta de un coro` | cantidad de elementos |
| `los versos que guarda una voz` | colección de versos de la voz |
| `las letras que guarda una voz` | colección de letras de la voz |
| `el libro vacío` | memoria por nombre vacía |
| `lo que guarda un libro bajo un nombre` | valor asociado a ese nombre; si falta, neutro |
| `el canto vacío` | canto (secuencia de octetos) vacío |
| `el canto de mi sombra` | canto con los octetos del ejecutable propio |
| `el canto de una voz` | canto con los octetos de la voz |
| `la cuenta de octetos de un canto` | cantidad de octetos del canto |
| `el octeto que habita en un canto en el lugar de un número` | octeto del canto; fuera de rango da nada |
| `el eco de un nombre con un tesoro y otro tesoro` | resultado de invocar ese eco con argumentos |

Precedencia: la repetición y el reparto ligan más que el abrazo y el despojo; los paréntesis `( ... )` agrupan. El empate se resuelve de izquierda a derecha. La comparación liga menos que la aritmética.

### Cláusulas (versos con efecto)

| Forma poética | Efecto |
| --- | --- |
| `un nombre vale una expresión.` | liga o reemplaza el nombre con el valor |
| `Proclamo una expresión.` | escribe el valor sin salto; número decimal o voz |
| `Dejo la voz una expresión.` | escribe la voz sin salto |
| `Dejo la letra una expresión.` | escribe el octeto como letra |
| `Trazo un silencio.` | escribe salto de línea |
| `Sumo una expresión al coro de un nombre.` | agrega al final de la colección |
| `Anoto una expresión en el libro de un nombre bajo un nombre.` | guarda valor bajo ese nombre |
| `Sumo el octeto de una expresión al canto de un nombre.` | agrega un octeto |
| `Sumo la voz de una expresión al canto de un nombre.` | agrega los octetos de una voz |
| `Sumo el canto de una expresión al canto de un nombre.` | agrega los octetos de otro canto |
| `Recorto el canto de un nombre hasta una expresión.` | deja los primeros octetos indicados |
| `Vierto el canto de un nombre en el aliento.` | escribe todos sus octetos en la salida |
| `Devuelvo una expresión.` | termina el eco actual con ese valor |
| `Fin.` | termina el poema con código 0 |

`Proclamo` y `Dejo` no agregan salto; `Trazo un silencio` lo agrega. Para texto, `Dejo la voz` escribe la voz; `Proclamo` escribe voz o número según el valor. Un valor de otro tipo escribe `0` como neutro.

### Control poético

| Forma poética | Efecto |
| --- | --- |
| `Si una condición, una cláusula.` | ejecuta la cláusula si la condición es verdadera |
| `Si una condición:` seguido de estrofa | ejecuta la estrofa si es verdadera |
| `Si no, una cláusula.` | alternativa del `Si` inmediato |
| `Mientras una condición, una cláusula.` | repite la cláusula mientras sea verdadera |
| `Mientras una condición:` seguido de estrofa | repite la estrofa mientras sea verdadera |
| `Por cada nombre en una colección:` seguido de estrofa | recorre elementos y liga el nombre en cada vuelta |
| `Repito una cláusula tantas veces como una expresión.` | repite la cláusula esa cantidad de veces (menos que nada = ninguna) |
| `Rompo.` | sale del recorrido actual |

Verdad total: número distinto de la nada es verdadero; voz no vacía es verdadera; coro o libro no vacíos verdaderos; canto no vacío verdadero; la nada, el silencio y las colecciones vacías son falsos. `no es` niega una comparación o una verdad. Un `Si no` sin `Si` previo es neutro.

### Nombres, ámbito y figuras

- Un nombre ligado por `vale` vive en el ámbito actual. La ligadura más interna gana; si no está en el ámbito, se busca en el ámbito que encierra y luego en el programa.
- `o sea` crea alias entre dos frases en el ámbito actual.
- `Eco` define un canto diferido con nombres propios:
  `El eco de un nombre con un nombre y otro nombre:` seguido de estrofa. Se invoca como cláusula o como expresión. Los nombres propios se ligan en un ámbito nuevo que ve a los de afuera.
- `Hechizo` define una figura expandible en compilación:
  `El hechizo «un patrón» despliega:` seguido de estrofa. El patrón usa los marcadores `algo`, `aquello` y `aquello otro` como huecos. Todo verso que empiece con el patrón, con los huecos capturando expresiones o nombres, se reemplaza por la estrofa con los huecos sustituidos. Un hechizo no tiene efecto en ejecución propio.
- Los hechizos se expanden antes de analizar expresiones, en orden de fuente. Un verso que no coincide con ningún patrón sigue su lectura normal.
- `o sea`, `y`, `o`, `pero`, `aunque`, `;` conservan su función de composición determinista sobre cláusulas. `y` dentro de una expresión forma colección o unión según contexto; en una oración separa cláusulas.

### Ejemplo: calculadora en ocho versos

```
La primera cifra vale lo que escucho.
El rumbo del viento vale la voz del aliento.
La segunda cifra vale lo que escucho.
Si el rumbo del viento nace en la voz «reúne», proclamo el abrazo de la primera cifra con la segunda cifra.
Si el rumbo del viento nace en la voz «despoja», proclamo lo que queda de la primera cifra sin la segunda cifra.
Si el rumbo del viento nace en la voz «brota», proclamo la primera cifra repetida la segunda cifra veces.
Si el rumbo del viento nace en la voz «reparte», proclamo la primera cifra repartida entre la segunda cifra.
Trazo un silencio.
```

### Ejemplo: rombo en pocas estrofas

```
El radio del cielo vale lo que escucho.
Las horas que bajan valen el radio del cielo.
Mientras las horas que bajan:
  Repito dejo la voz « » tantas veces como lo que queda del radio del cielo sin las horas que bajan.
  Repito dejo la voz «*» tantas veces como lo que queda de las horas que bajan repetidas el número dos veces sin el número uno.
  Trazo un silencio.
  Las horas que bajan valen lo que queda de las horas que bajan sin el número uno.
Las horas que suben valen lo que queda del radio del cielo sin el número uno.
Mientras las horas que suben:
  Repito dejo la voz « » tantas veces como las horas que suben.
  Repito dejo la voz «*» tantas veces como lo que queda del radio del cielo repetido el número dos veces sin las horas que suben repetidas el número dos veces sin el número uno.
  Trazo un silencio.
  Las horas que suben valen lo que queda de las horas que suben sin el número uno.
Fin.
```

## Lenguaje de arranque y compilador breve

El compilador autohospedado se escribe en el núcleo poético de este diseño. Su fuente usa solo formas del núcleo que él mismo sabe compilar:

- ligaduras `vale`, expresiones aritméticas y de texto, y comparaciones;
- `Si`, `Mientras`, `Por cada`, `Repito`, `Rompo`;
- coros, libros, cantos, voces y ecos;
- hechizos para agrupar reglas de compilación en una línea cada una.

El compilador es una tabla de reglas: recorre los versos de la fuente, expande hechizos, prueba prefijos poéticos, emite octetos al canto del bytecode, registra etiquetas y pendientes en libros y coros, los parchea y escribe el ejecutable. No hay versos de pila para el usuario ni para el compilador.

Cadena de etapas:

1. `binarios/prosodia_semilla` es la semilla VM.
2. `prosodia` (etapa 0, C de construcción) compila el compilador poético a `binarios/etapa1` (ELF con semilla y bytecode).
3. `binarios/etapa1 < compilador/fuente.prs > binarios/etapa2`.
4. `binarios/etapa2 < compilador/fuente.prs > binarios/etapa3`.
5. `cmp binarios/etapa2 binarios/etapa3`. Punto fijo real.

La etapa 0 en C existe solo para arrancar y no se invoca en tiempo de ejecución. El compilador poético del repo sustituye a `compilador/fuente.prs` actual (mil líneas de pila) y se mantiene como fuente de verdad.

Objetivo de tamaño: el compilador poético completo, con expansión de hechizos, análisis de expresiones y emisión, cabe en unas 120 a 180 líneas de poesía. Las reglas base de versos van en hechizos de una línea.

## Semántica total

- División y módulo entre cero dan cero.
- Índices negativos o fuera de rango en coros, voces y cantos dan neutro: número cero, voz vacía, o el valor por defecto del tipo.
- Un nombre no ligado citado como valor crea nominal nuevo y lo liga; no aborta.
- Un `Eco` que se agota en pila o pasos devuelve neutro sin abortar.
- Un libro sin clave da neutro.
- Un canto que crece más allá del tope deja de aceptar octetos sin abortar.
- Cualquier verso sin forma reconocible es un nominal neutro; nunca hay error de sintaxis.
- `Fin` termina con código 0. Una entrada agotada devuelve cero o silencio según la forma.

## Qué se conserva y qué se reemplaza

- Se conserva la semilla VM y el formato ELF con pie `PRSB1`.
- Se amplía la semilla con las operaciones de voces, coros, libros, cantos y lectura total que el compilador necesita.
- Se reemplaza la superficie de `compilador/compilador.c` por la nueva superficie poética.
- Se reemplaza `compilador/fuente.prs` por el compilador breve en el nuevo núcleo.
- Se reescriben `ejemplos/calculadora.prs`, `ejemplos/ascii.prs`, `lengua/gramatica.md`, `pruebas/ejecutar.sh`, `pruebas/autohospedaje/verificar.sh`, `construir`, `README.md` y `docs/INDEX.md` según corresponda.
- Se retiran las pruebas de pila que contradigan la nueva superficie; se conservan las de totalidad, determinismo y aplicaciones adaptadas.

## Verificación

- `./construir` exit 0.
- `./probar` exit 0 con calculadora, rombo, totalidad, determinismo y gramática poética.
- `./herramientas/verificar.sh` exit 0 sin vocabulario inglés prohibido ni código Python.
- `pruebas/autohospedaje/verificar.sh` exit 0 con `cmp etapa2 etapa3` idéntico.
- `binarios/etapa2` ejecutable y `./prosodia version` correcto.
- Calculadora responde `12`, `0`, `17`, `42`; rombo dibuja las siete filas esperadas.
