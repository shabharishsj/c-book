#include <stdio.h>

int main(void)
{
    int number = 0;

    printf("Number: ");
    if (scanf("%d", &number) != 1) {
        return 1;
    }

    return 0;
}
