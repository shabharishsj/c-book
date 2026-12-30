#include <stdio.h>

void print_in_base(int number, int base)
{
    if (number >= base) {
        print_in_base(number / base, base);
    }
    printf("%d", number % base);
}

int main(void)
{
    int number = 0;
    int base = 0;

    printf("Number and base: ");
    if (scanf("%d %d", &number, &base) != 2 || number < 0 || number > 1000000
        || base < 2 || base > 10) {
        printf("Wrong input.\n");
        return 1;
    }

    print_in_base(number, base);
    printf("\n");
    return 0;
}
