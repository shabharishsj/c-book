#include <stdio.h>

int main(void)
{
    char group = '?';
    int price = 0;

    printf("Group (c/s/a): ");
    if (scanf(" %c", &group) != 1) {
        return 1;
    }

    switch (group) {
    case 'c':
        price = 5;
        break;
    case 's':
        price = 8;
        break;
    case 'a':
        price = 12;
        break;
    default:
        printf("Unknown.\n");
        break;
    }

    printf("Price: %d\n", price);
    return 0;
}
