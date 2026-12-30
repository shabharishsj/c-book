#include <stdio.h>

int main(void)
{
    int number = 0;
    int count = 0;
    int total = 0;

    while (scanf("%d", &number) == 1) {
        total += number;
        count++;
    }

    printf("%d numbers, total %d\n", count, total);
    return 0;
}
