#include <stdio.h>

int main(void)
{
    char letter = 'A';

    printf("%c\n", letter + 1);
    printf("%d\n", 'C' - 'A');
    printf("%d\n", 'a' - 'A');

    letter++;
    letter += 2;
    printf("%c\n", letter);
    return 0;
}
