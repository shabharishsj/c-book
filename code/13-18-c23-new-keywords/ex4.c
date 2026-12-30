#include <stdio.h>

static void print_grouped(unsigned int number, unsigned int base, int group)
{
    char text[50] = {};                 /* 32 digits, 7 apostrophes, and a 0 at the end */
    char *p = &text[sizeof text - 1];
    int place = 0;

    do {
        if (place > 0 && place % group == 0) {
            *--p = '\'';
        }
        *--p = (char)('0' + number % base);
        number /= base;
        place++;
    } while (number > 0);
    printf("%s\n", p);
}

int main(void)
{
    unsigned int number = 0;

    if (scanf("%u", &number) != 1) {
        return 1;
    }
    print_grouped(number, 10, 3);
    printf("0b");
    print_grouped(number, 2, 4);
    return 0;
}
