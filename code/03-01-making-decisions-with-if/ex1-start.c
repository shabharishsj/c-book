#include <stdio.h>

int main(void)
{
    int fuel = 12;

    if (fuel < 10) {
        printf("Refuel now!\n");
    } else if (fuel < 20) {
        printf("Refuel soon.\n");
    } else {
        printf("Enough fuel.\n");
    }

    if (fuel > 0) {
        printf("The engine runs.\n");
    }
    printf("Fuel: %d\n", fuel);
    return 0;
}
