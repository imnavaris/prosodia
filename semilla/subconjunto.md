# Subconjunto de arranque

Máquina de pila con memoria plana de 16 MiB, celdas de 64 bits little-endian y etiquetas `<nombre>` de minúsculas y dígitos.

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
| `Pido al sistema <n>.` | pop rdi, pop rsi, pop rdx en ese orden; syscall Linux `n`; apila rax |
| `Fin.` | termina con código 0 |
| `Guardo en <nombre>.` | pop valor; guarda celda de 64 bits en la variable nombrada |
| `Traigo de <nombre>.` | apila el valor de la variable nombrada (0 si no existe) |
| `Traigo el octeto.` | pop dirección; apila el octeto (0–255) de memoria |
| `Guardo el octeto.` | pop dirección, pop valor; guarda el octeto bajo en memoria |
| `Si la cima es cero, salto a <nombre>.` | pop y salta si es cero |
| `Escribe el número.` | pop valor; escribe entero decimal con signo |
| `Escribe el salto.` | escribe salto de línea |
| `Escribe la letra.` | pop valor; escribe su octeto bajo |
| `Leo un número.` | lee entero decimal de entrada y lo apila |
| `Leo un signo.` | lee siguiente signo de entrada y lo apila |

Líneas vacías se ignoran. Etiqueta indefinida o verso fuera de tabla: el ensamblador de semilla termina con código 2 y diagnóstico `SEM_ERR` por stderr.

El ejecutable generado es una copia del binario semilla con el bytecode añadido al final (`PRSB1`, u64 de longitud, bytecode). Si el binario semilla se ejecuta sin bytecode, compila stdin y escribe el ejecutable por stdout; si ya tiene bytecode, ejecuta el programa.
