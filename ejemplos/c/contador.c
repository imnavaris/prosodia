#include <stdio.h>

struct Cuenta {
    int saldo;
    int movimientos;
};

static void depositar(struct Cuenta *c, int monto) {
    if (monto > 0) {
        c->saldo += monto;
        c->movimientos++;
    }
}

int main(void) {
    struct Cuenta c = {0, 0};
    int montos[] = {50, -20, 100, 0, 30};
    for (int i = 0; i < 5; i++) {
        if (montos[i] > 0) depositar(&c, montos[i]);
        else puts("Ignorado");
    }
    printf("Saldo: %d, movimientos: %d\n", c.saldo, c.movimientos);
    return 0;
}
