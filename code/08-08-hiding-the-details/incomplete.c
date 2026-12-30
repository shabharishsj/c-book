#include <stdio.h>

struct counter;

int main(void)
{
    struct counter c;
    struct counter *p = NULL;

    p->value = 5;
    printf("%zu\n", sizeof *p);
    return 0;
}
