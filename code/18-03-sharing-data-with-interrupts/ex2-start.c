#include <stdio.h>

static unsigned int locked;                     /* 1: no interrupt comes */

static unsigned int critical_begin(void)
{
    locked = 1;                                 /* TODO */
    return 0;
}

static void critical_end(unsigned int before)
{
    (void)before;                               /* TODO */
    locked = 0;
}

static void inner(void)
{
    unsigned int before = critical_begin();

    printf("%u ", locked);
    critical_end(before);
}

int main(void)
{
    unsigned int before = critical_begin();

    printf("%u ", locked);
    inner();
    printf("%u ", locked);
    critical_end(before);
    printf("%u\n", locked);
    return 0;
}
