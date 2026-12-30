#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>

/* Takes one if there is something left. Never goes below 0. */
static bool take_one(atomic_int *stock)
{
    int seen = atomic_load(stock);

    while (seen > 0) {
        if (atomic_compare_exchange_weak(stock, &seen, seen - 1)) {
            return true;
        }
        /* somebody was faster. seen now contains the present value */
    }
    return false;
}

int main(void)
{
    atomic_int stock = 2;

    for (int i = 0; i < 3; i++) {
        printf("%s\n", take_one(&stock) ? "taken" : "nothing left");
    }
    printf("%d\n", atomic_load(&stock));
    return 0;
}
