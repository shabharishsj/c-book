#include <stdio.h>

int main(void)
{
    int value = 5;
    int other = 3;

    __asm__ ("addl %1, %0\n\t"
             "imull %1, %0"
             : "+r" (value)
             : "r" (other)
             : "cc");
    printf("%d\n", value);
    return 0;
}
