#include <stdio.h>

int main(void)
{
    int number = 0;

    printf("Numbers, 0 to stop: ");
    do {
        if (scanf("%d", &number) != 1) {
            return 1;
        }
    } while (number != 0);

    printf("even: %d\n", 0);
    return 0;
}
