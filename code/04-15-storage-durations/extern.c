#include <stdio.h>

extern int total;    /* a declaration: it exists somewhere */

void add(int amount)
{
    total += amount;
}

int main(void)
{
    add(3);
    add(4);
    printf("%d\n", total);
    return 0;
}

int total = 0;       /* the definition: here it is */
