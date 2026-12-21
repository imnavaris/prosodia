# Contrato de arranque: Linux x86-64

## Frontera de confianza

`arranque.asm` se ensambla con GNU as. El enlazador resuelve las referencias internas de la plantilla plana con origen cero. El enlace binario incorpora la plantilla al programa C freestanding. No se incluye una copia de la traducción de `nucleo/` en la semilla. Los 16 KiB iniciales son comunes a todos los programas: encabezados, arranque, rutinas de entrada y salida, mensajes y tabla de instrucciones. La plantilla no busca versos, no decide qué instrucciones seleccionar ni resuelve los saltos del programa. El traductor C y los versos de `nucleo/` implementan esas operaciones por separado.

`construir` concatena, en orden, lexemas, selector, enlaces y binario. Los fragmentos forman un único poema. La etapa cero lo compila. La etapa uno recibe exactamente esa fuente por entrada estándar. No lee archivos de configuración ni invoca herramientas. Ambas escriben el ELF en salida estándar. El comparador exige secciones no vacías y compara también las imágenes enteras y una tercera generación. Esto demuestra un punto fijo de este subconjunto; no prueba por sí solo la corrección de su semántica.

## Formato

ELF64 de tipo ejecutable, little endian, máquina 62. Sin intérprete, fecha, identificador de construcción, importaciones ni reubicaciones en el producto. Dos segmentos: imagen de lectura y ejecución en 0x400000; cuatro MiB de memoria privada de lectura y escritura a partir de 0x800000, inicializada a cero por Linux. El campo de tamaño del primer segmento se escribe en los desplazamientos 96 y 104; el tamaño de .text en 288. La sección .inicio empieza en 1024, .data en 4096 (mensajes constantes de solo lectura), .rodata en 8192 y .text en 16384. No hay emisores PE, Mach-O ni ARM64 en esta entrega.

## Convención privada

Entrada Linux sin biblioteca, pila inicial alineada a 16 bytes, R14 conserva su dirección, R15 es la base del ELF y RBP la de las celdas. RSP apunta a la cima de la pila de valores de 64 bits; cada inserción lo reduce ocho octetos. Las rutinas internas de lectura y escritura son hojas privadas sin uso de SIMD ni llamadas C; pueden entrar con alineación de ocho octetos. Preservan RBX, RBP y R12 a R15. RAX, RCX, RDX, RSI, RDI, R8 a R11 y las banderas son volátiles. La semilla C usa la ABI System V con pila alineada a 16 antes de llamar a traducir. Las llamadas al sistema son leer, escribir y salir. El cargador reserva las páginas al iniciar. No se implementan envoltorios de apertura o reserva dinámica. La entrada y la salida se redirigen desde la consola.

## Representación y flujo

Cada registro del vocabulario ocupa 128 octetos: texto UTF-8 terminado en cero y relleno hasta 80, longitud, clase y espacio para 46 octetos de código. El registro vacío detiene la búsqueda. Clase cero: instrucción simple. Uno y dos: apertura y cierre de ronda. Tres y cuatro: condición y cierre. Cinco: salida. Cada cierre valida la cima y reescribe el desplazamiento relativo de 32 bits de su salto. Se admiten hasta 4096 bloques y 65535 octetos de fuente canónica. La semilla acepta un verso exacto por línea LF y omite las líneas vacías. La consola externa realiza la normalización antes de invocar al compilador.

## Guía para leer los versos

* Guarda y Recuerda consumen y recuperan una celda. Orilla y horizonte delimitan la entrada; origen marca el comienzo del verso; huella y espejo recorren el registro; cauce es el cursor de salida; altura apunta al próximo marco; sombra es la clase; ritmo, distancia y destino son temporales.
* Brilla y Brillan apilan la cantidad nombrada. Duerme la nada apila cero. Une, Separa, Mide, Compara y Trenza toman dos operandos en orden de aparición y calculan suma, resta, menor sin signo, igualdad y conjunción bit a bit. Niega convierte cero en uno y cualquier otro valor en cero. La aritmética es modular de 64 bits.
* Si canta el viento consume la condición y salta al cierre cuando vale cero. Continúa la ronda consume la condición y vuelve al comienzo cuando vale distinto de cero. Descansa el mundo termina con éxito. Se rompe el silencio termina con error.
* Bebe del río carga la entrada, agrega un salto final y apila el límite. Termina el verso vale diez. Escucha la gota y Escucha el mar leen uno y ocho octetos de una dirección. Vierte el mar y Graba la señal reciben valor y dirección, escriben ocho o cuatro octetos. Traslada la corriente recibe origen, destino y longitud. Crece y Cruza el bosque representan 128 y 80. Las piedras indican los campos del ELF. Abre el cauce copia la plantilla en la salida; Entrega el canto consume una longitud y escribe ese prefijo. Canta la luz sobre el río imprime ese verso.
* Memoria de trabajo: celdas en 0x800000, marcos desde 0x810000 hasta 0x820000 sin incluir, fuente en 0x900000, salida en 0xa00000. El máximo de escritura de código excluye los últimos 64 octetos del segmento.

No hay aislamiento de programas: los versos de memoria son primitivas de bajo nivel. La verificación de profundidad de pila de la consola no valida punteros, terminación ni efectos. No ejecutes fuentes de terceros sin auditarlas. Los compiladores crudos confían en el equilibrio de pila de la fuente, y solo comprueban vocabulario, tamaño, bloques y terminación sintáctica.
