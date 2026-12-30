#include <stdio.h>

static void clear(int *p)
{
    __asm__ volatile ("movl $0, (%0)" : : "r" (p) : "memory");
}

int main(void)
{
    int x = 5;

    clear(&x);
    printf("%d\n", x);
    return 0;
}
