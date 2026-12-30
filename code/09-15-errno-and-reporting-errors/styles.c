#include <errno.h>
#include <stdbool.h>
#include <stdio.h>

/* 1. bool: it worked or it did not. The result comes by a pointer. */
static bool divide(int a, int b, int *result)
{
    if (b == 0) {
        return false;
    }
    *result = a / b;
    return true;
}

/* 2. An enum: if there are several reasons that the caller has to tell apart. */
enum tank_error { TANK_OK, TANK_FULL, TANK_BAD_AMOUNT };

static enum tank_error tank_fill(int *litres, int amount)
{
    if (amount <= 0) {
        return TANK_BAD_AMOUNT;
    }
    if (*litres + amount > 100) {
        return TANK_FULL;
    }
    *litres += amount;
    return TANK_OK;
}

/* 3. As the library does it: -1, and the reason in errno. */
static int set_speed(int *speed, int value)
{
    if (value < 0 || value > 50) {
        errno = EINVAL;
        return -1;
    }
    *speed = value;
    return 0;
}

int main(void)
{
    int result = 0;
    int litres = 80;
    int speed = 0;

    if (!divide(7, 0, &result)) {
        printf("cannot divide\n");
    }
    if (tank_fill(&litres, 30) == TANK_FULL) {
        printf("tank is full\n");
    }
    if (set_speed(&speed, 99) != 0) {
        perror("set_speed");
    }
    return 0;
}
