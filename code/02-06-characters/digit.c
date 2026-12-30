#include <stdio.h>

int main(void)
{
    char typed = '7';
    int value = typed - '0';

    printf("typed:    %d\n", typed);
    printf("value:    %d\n", value);
    printf("doubled:  %d\n", value * 2);
    printf("as digit: %c\n", 3 + '0');
    return 0;
}
