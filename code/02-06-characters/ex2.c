#include <stdio.h>

int main(void)
{
    char first = 'H';
    char second = 'A';
    char third = 'L';

    printf("%c%c%c\n", first, second, third);

    first++;
    second++;
    third++;
    printf("%c%c%c\n", first, second, third);
    return 0;
}
