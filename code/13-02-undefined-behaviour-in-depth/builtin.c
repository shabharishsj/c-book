#include <limits.h>
#include <stdio.h>

int main(void)
{
    int sum = 0;

    if (__builtin_add_overflow(INT_MAX, 1, &sum)) {
        printf("does not fit\n");
    }
    return 0;
}
