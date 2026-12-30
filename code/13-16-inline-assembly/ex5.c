#include <stdbool.h>
#include <stdio.h>

/* true, and the sum in *sum. false if it does not fit into an int. */
static bool add_checked(int a, int b, int *sum)
{
#if defined(__x86_64__)
    unsigned char overflow = 0;

    __asm__ ("addl %[b], %[a]\n\t"
             "seto %[overflow]"
             : [a] "+r" (a), [overflow] "=r" (overflow)
             : [b] "r" (b)
             : "cc");
    if (overflow != 0) {
        return false;
    }
    *sum = a;
    return true;
#else
    return !__builtin_add_overflow(a, b, sum);
#endif
}

int main(void)
{
    int a = 0;
    int b = 0;

    while (scanf("%d %d", &a, &b) == 2) {
        int sum = 0;

        if (add_checked(a, b, &sum)) {
            printf("%d\n", sum);
        } else {
            printf("overflow\n");
        }
    }
    return 0;
}
