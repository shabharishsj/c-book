#include <stdio.h>

void print_binary(int number)
{
    if (number >= 2) {
        print_binary(number / 2);
    }
    printf("%d", number % 2);
}

int main(void)
{
    for (int i = 0; i <= 5; i++) {
        print_binary(i * i);
        printf(" ");
    }
    printf("\n");
    return 0;
}
