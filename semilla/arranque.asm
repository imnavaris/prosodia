# GNU as, sintaxis Intel. Imagen plana, sin reubicaciones externas.
.intel_syntax noprefix
.section .text
.set base,0x400000
.set entrada,0x900000
.set salida,0xa00000
.set limite,0xc00000
.macro seccion nombre,tipo,atributos,inicio,tamano,alineacion
.long \nombre-nombres,\tipo
.quad \atributos,base+\inicio,\inicio,\tamano
.long 0,0
.quad \alineacion,0
.endm
imagen:
.byte 127,69,76,70,2,1,1,0
.quad 0
.short 2,62
.long 1
.quad base+inicio,64,192
.long 0
.short 64,56,2,64,6,5
.long 1,5
.quad 0,base,base,0,0,4096
.long 1,6
.quad 0,0x800000,0x800000,0,0x400000,4096
.org 256
seccion codigo,1,6,16384,0,16
seccion datos,1,2,8192,8192,16
seccion estado,1,2,4096,4096,16
seccion rutinas,1,6,1024,3072,16
.long cadenas-nombres,3
.quad 0,0,nombres,fin_nombres-nombres
.long 0,0
.quad 1,0
nombres: .byte 0
codigo: .asciz ".text"
datos: .asciz ".rodata"
estado: .asciz ".data"
rutinas: .asciz ".inicio"
cadenas: .asciz ".shstrtab"
fin_nombres:
.org 1024
inicio:
mov r14,rsp
and rsp,-16
mov ebp,0x800000
mov r15d,base
jmp cuerpo
leer:
mov esi,entrada
1: xor eax,eax
xor edi,edi
mov edx,65536+entrada
sub edx,esi
jz fallo
syscall
cmp rax,-4
je 1b
test rax,rax
js fallo
jz 2f
add rsi,rax
jmp 1b
2: mov byte ptr [rsi],10
lea rax,[rsi+1]
ret
escribir:
mov edi,1
1: mov eax,1
syscall
cmp rax,-4
je 1b
test rax,rax
jle fallo
add rsi,rax
sub rdx,rax
jnz 1b
ret
fallo:
mov edi,2
mov edx,fin_error-mensaje
lea rsi,[rip+mensaje]
mov eax,1
syscall
mov edi,1
jmp salir
exito: xor edi,edi
salir: mov eax,60
syscall
ud2
.org 4096
mensaje: .ascii "Error de núcleo: revisá los versos, los bloques y los límites de la semilla.\n"
fin_error:
saludo: .ascii "Canta la luz sobre el río.\n"
fin_saludo:
# Registro: 80 octetos de verso, longitud, clase, 46 octetos de instrucción.
.org 8192
.macro verso texto,clase=0
1: .asciz "\texto"
.org 1b+80
.byte 3f-2f,\clase
2:
.endm
.macro fin
3: .org 1b+128
.endm
.macro memoria nombre,desplazamiento
verso "Guarda \nombre\."
pop qword ptr [rbp+\desplazamiento]
fin
verso "Recuerda \nombre\."
push qword ptr [rbp+\desplazamiento]
fin
.endm
.macro cifra texto,valor
verso "\texto"
push \valor
fin
.endm
memoria "la orilla",0
memoria "el horizonte",8
memoria "el origen",16
memoria "la huella",24
memoria "el espejo",32
memoria "el cauce",40
memoria "la altura",48
memoria "la sombra",56
memoria "el ritmo",64
memoria "la distancia",72
memoria "el destino",80
cifra "Duerme la nada.",0
cifra "Brilla una estrella.",1
cifra "Brillan dos estrellas.",2
cifra "Brillan tres estrellas.",3
cifra "Brillan cuatro estrellas.",4
cifra "Brillan ocho estrellas.",8
cifra "Termina el verso.",10
cifra "Cruza el bosque.",80
cifra "Crece el bosque.",128
cifra "Nace la orilla.",entrada
cifra "Nace el bosque.",0x402000
cifra "Nace la altura.",0x810000
cifra "Se pierde la altura.",0x820000
cifra "Nace el cauce.",salida+16384
cifra "Se pierde el cauce.",limite-64
verso "Bebe del río."
lea rax,[r15+leer]
call rax
push rax
fin
verso "Une las aguas."
pop rax
add [rsp],rax
fin
verso "Separa las aguas."
pop rax
sub [rsp],rax
fin
verso "Mide la distancia."
pop rax
pop rcx
cmp rcx,rax
setb al
movzx eax,al
push rax
fin
verso "Compara las luces."
pop rax
pop rcx
cmp rcx,rax
sete al
movzx eax,al
push rax
fin
verso "Niega la luz."
pop rax
test rax,rax
sete al
movzx eax,al
push rax
fin
verso "Trenza las luces."
pop rax
and [rsp],rax
fin
verso "Escucha la gota."
pop rax
movzx eax,byte ptr [rax]
push rax
fin
verso "Escucha el mar."
pop rax
push qword ptr [rax]
fin
verso "Vierte el mar."
pop rax
pop qword ptr [rax]
fin
verso "Graba la señal."
pop rax
pop rcx
mov [rax],ecx
fin
verso "Traslada la corriente."
pop rcx
pop rdi
pop rsi
rep movsb
fin
verso "Comienza la ronda.",1
fin
verso "Continúa la ronda.",2
pop rax
test rax,rax
.byte 15,133
.long 0
fin
verso "Si canta el viento,",3
pop rax
test rax,rax
.byte 15,132
.long 0
fin
verso "calla la noche.",4
fin
verso "Se rompe el silencio."
lea rax,[r15+fallo]
jmp rax
fin
verso "Abre el cauce."
mov esi,base
mov edi,salida
mov ecx,16384
rep movsb
fin
verso "Entrega el canto."
pop rdx
mov esi,salida
lea rax,[r15+escribir]
call rax
fin
verso "Canta la luz sobre el río."
lea rsi,[r15+saludo]
mov edx,fin_saludo-saludo
lea rax,[r15+escribir]
call rax
fin
verso "Descansa el mundo.",5
lea rax,[r15+exito]
jmp rax
fin
cifra "Brillan cinco estrellas.",5
cifra "Nace la memoria.",salida
cifra "Pesa la primera piedra.",salida+96
cifra "Pesa la segunda piedra.",salida+104
cifra "Pesa la última piedra.",salida+288
.org 16384
cuerpo:
