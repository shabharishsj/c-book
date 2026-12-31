#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

static long sum_to(long n)
{
    long sum = 0;

    for (long i = 1; i <= n; i++) {
        sum += i;
    }
    return sum;
}

int main(void)
{
    long result = 0;

    /* TODO: pipe, fork. The child calculates sum_to(100000) and sends it. */
    (void)sum_to;
    printf("sum %ld\n", result);
    return 0;
}
