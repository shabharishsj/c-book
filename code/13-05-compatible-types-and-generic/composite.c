#include <stdio.h>

extern int table[];                     /* how many? Not known yet. */

int table[5] = {1, 2, 3, 4, 5};

int main(void)
{
    printf("%zu\n", sizeof table / sizeof table[0]);
    return 0;
}
