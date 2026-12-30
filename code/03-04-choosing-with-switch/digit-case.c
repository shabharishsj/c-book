#include <stdio.h>

int main(void)
{
    char choice = '?';

    printf("1 = tea, 2 = coffee: ");
    if (scanf(" %c", &choice) != 1) {
        return 1;
    }

    switch (choice) {
    case 1:
        printf("Tea\n");
        break;
    case 2:
        printf("Coffee\n");
        break;
    default:
        printf("Unknown\n");
        break;
    }
    return 0;
}
