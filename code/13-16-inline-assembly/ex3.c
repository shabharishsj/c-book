#include <stdio.h>

enum { MAX = 100 };

/* count must be at least 1 */
static int sum(const int *values, int count)
{
    int total = 0;

    __asm__ ("1:\n\t"
             "addl (%1), %0\n\t"
             "addq $4, %1\n\t"
             "subl $1, %2\n\t"
             "jnz 1b"
             : "+r" (total), "+r" (values), "+r" (count)
             :
             : "cc", "memory");
    return total;
}

int main(void)
{
    int values[MAX] = {0};
    int count = 0;

    while (count < MAX && scanf("%d", &values[count]) == 1) {
        count++;
    }
    if (count == 0) {
        return 1;
    }

    int total = sum(values, count);

    printf("%d numbers, sum %d\n", count, total);
    return 0;
}
