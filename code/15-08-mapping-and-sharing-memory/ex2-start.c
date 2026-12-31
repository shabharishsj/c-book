#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

enum { CHILDREN = 4, PART = 1000 };

int main(void)
{
    long total = 0;

    /* TODO: shared memory for CHILDREN results, fork, wait, add up */
    printf("total %ld\n", total);
    return 0;
}
