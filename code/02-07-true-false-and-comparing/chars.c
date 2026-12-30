#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    char answer = 'y';

    bool said_yes = answer == 'y';
    bool after_a = answer > 'a';

    printf("%d %d\n", said_yes, after_a);
    return 0;
}
