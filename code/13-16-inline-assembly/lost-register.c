#include <stdio.h>

__attribute__((noinline))
static int total(int a, int b, int c, int d)
{
    __asm__ ("movl %0, %%ecx\n\t"
             "addl %%ecx, %0\n\t"
             "addl %%ecx, %0"
             : "+r" (a)
             :
             : "cc");
    return a + b + c + d;
}

int main(void)
{
    printf("%d\n", total(1, 10, 100, 1000));
    return 0;
}
