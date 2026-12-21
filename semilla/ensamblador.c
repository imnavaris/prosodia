/* Semilla para Linux x86-64. Entrada estándar: versos; salida: ELF. */
typedef unsigned char Octeto;
typedef unsigned long Natural;
extern const Octeto _binary_imagen_start[];
static Octeto texto[65537], imagen[2097152];
static struct Marco { Natural lugar, clase; } pila[4096];
static long transferir(long orden, long canal, const void *datos, Natural cantidad) {
    long resultado;
    __asm__ volatile("syscall" : "=a"(resultado) : "a"(orden),"D"(canal),"S"(datos),"d"(cantidad) : "rcx","r11","memory");
    return resultado;
}
static _Noreturn void salir(long estado) {
    __asm__ volatile("syscall" :: "a"(60), "D"(estado) : "memory");
    __builtin_unreachable();
}
static _Noreturn void rechazar(void) {
    static const char aviso[]="Error de núcleo: revisá los versos, los bloques y los límites de la semilla.\n";
    transferir(1,2,aviso,sizeof aviso-1);
    salir(1);
}
static void guardar(Natural donde, Natural valor) {
    for (unsigned i=0;i<4;i++) imagen[donde+i]=(Octeto)(valor>>(8*i));
}
_Noreturn void traducir(void) {
    Natural total=0, fin=16384, profundidad=0, clase=0;
    for (;;) {
        long leidos=transferir(0,0,texto+total,65536-total);
        if (leidos==-4) continue;
        if (leidos<0) rechazar();
        if (!leidos) break;
        total+=(Natural)leidos;
        if (total>=65536) rechazar();
    }
    texto[total++]=10;
    for (Natural i=0;i<fin;i++) imagen[i]=_binary_imagen_start[i];
    for (Natural i=0;i<total;) {
        Natural inicio=i;
        while (texto[i]!=10) i++;
        Natural largo=i++-inicio;
        if (!largo) continue;
        const Octeto *registro=imagen+8192;
        for (;;registro+=128) {
            if (!registro[0]) rechazar();
            Natural j=0;
            while (j<largo && registro[j] && registro[j]==texto[inicio+j]) j++;
            if (j==largo && !registro[j]) break;
        }
        if (fin>=sizeof imagen-64) rechazar();
        clase=registro[81];
        for (Natural j=0;j<registro[80];j++) imagen[fin++]=registro[82+j];
        if (clase==1 || clase==3) {
            if (profundidad>=4096) rechazar();
            pila[profundidad++]=(struct Marco){fin,clase};
        } else if (clase==2 || clase==4) {
            if (!profundidad) rechazar();
            struct Marco anterior=pila[--profundidad];
            if (anterior.clase+1!=clase) rechazar();
            if (clase==2) guardar(fin-4,anterior.lugar-fin);
            else guardar(anterior.lugar-4,fin-anterior.lugar);
        }
    }
    if (profundidad || clase!=5) rechazar();
    guardar(96,fin); guardar(104,fin); guardar(288,fin-16384);
    for (Natural pos=0;pos<fin;) {
        long escritos=transferir(1,1,imagen+pos,fin-pos);
        if (escritos==-4) continue;
        if (escritos<=0) rechazar();
        pos+=(Natural)escritos;
    }
    salir(0);
}
__asm__(".global _start\n_start:\n andq $-16,%rsp\n call traducir\n");
