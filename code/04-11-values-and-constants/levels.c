#include <stdio.h>

enum { LOW, MEDIUM, HIGH };

int main(void)
{
    int power = MEDIUM;

    switch (power) {
    case LOW:
        printf("saving energy\n");
        break;
    case MEDIUM:
        printf("normal\n");
        break;
    case HIGH:
        printf("full power\n");
        break;
    default:
        printf("unknown: %d\n", power);
        break;
    }
    return 0;
}
