#include <stdio.h>
#include <stdlib.h>

/* BROKEN - do not copy */
__attribute__((noinline))
static int add_text(int a, const char *text)
{
    int b = atoi(text);
    int result;

    __asm__ ("movl %1, %0\n\t"
             "addl %2, %0"
             : "=r" (result)
             : "r" (a), "r" (b)
             : "cc");
    return result;
}

int main(void)
{
    printf("%d\n", add_text(30, "4"));
    return 0;
}
