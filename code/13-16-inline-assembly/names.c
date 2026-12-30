#include <stdio.h>

/* 10 * tens + ones */
static int join_digits(int tens, int ones)
{
    int result = tens;

    __asm__ ("imull $10, %[result]\n\t"
             "addl %[ones], %[result]"
             : [result] "+r" (result)
             : [ones] "r" (ones)
             : "cc");
    return result;
}

int main(void)
{
    printf("%d\n", join_digits(4, 2));
    return 0;
}
