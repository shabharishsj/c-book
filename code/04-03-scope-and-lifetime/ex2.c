#include <stdio.h>

int main(void)
{
    int number = 0;
    int even = 0;

    printf("Numbers, 0 to stop: ");
    do {
        if (scanf("%d", &number) != 1) {
            return 1;
        }
        if (number != 0 && number % 2 == 0) {
            even++;
        }
    } while (number != 0);

    printf("even: %d\n", even);
    return 0;
}
