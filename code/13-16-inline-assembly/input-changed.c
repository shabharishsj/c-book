#include <stdio.h>

/* BROKEN - do not copy */
static void wait_steps(int n)
{
    __asm__ volatile ("1:\n\t"
                      "subl $1, %0\n\t"
                      "jnz 1b"
                      :
                      : "r" (n)
                      : "cc");
}

int main(void)
{
    int n = 0;

    if (scanf("%d", &n) != 1 || n < 1) {
        return 1;
    }
    wait_steps(n);
    printf("waited %d steps\n", n);
    return 0;
}
