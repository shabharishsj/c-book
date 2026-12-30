#include <stdio.h>

int main(void)
{
    char letter = 'k';

    printf("%c is number %d\n", letter, letter);
    printf("capital: %c\n", letter - 'a' + 'A');
    printf("place in the alphabet: %d\n", letter - 'a' + 1);
    return 0;
}
