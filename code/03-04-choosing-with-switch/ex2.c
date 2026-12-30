#include <stdio.h>

int main(void)
{
    char light = '?';

    printf("Light (r/y/g): ");
    if (scanf(" %c", &light) != 1) {
        return 1;
    }

    switch (light) {
    case 'r':
    case 'R':
        printf("Stop.\n");
        break;
    case 'y':
    case 'Y':
        printf("Get ready.\n");
        break;
    case 'g':
    case 'G':
        printf("Go.\n");
        break;
    default:
        printf("The light is broken. Be careful.\n");
        break;
    }
    return 0;
}
