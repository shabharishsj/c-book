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
    }
    return 0;
}
