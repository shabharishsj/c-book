#include <stdio.h>

int add(int a, int b)
{
    int result = a;

    __asm__ ("addl %1, %0"
             : "+r" (result)
             : "r" (b)
             : "cc");
    return result;
}

int main(void)
{
    printf("%d\n", add(30, 4));
    return 0;
}
