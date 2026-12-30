#include <stdio.h>
#include <stdlib.h>

static long in_use = 0;

static void *count_malloc(size_t size)
{
    void *p = malloc(size);

    in_use += p != NULL ? 1 : 0;
    return p;
}

static void count_free(void *p)
{
    in_use -= p != NULL ? 1 : 0;
    free(p);
}

int main(void)
{
    int *kept[3] = {NULL};

    for (int i = 0; i < 3; i++) {
        kept[i] = count_malloc(sizeof *kept[i]);
    }
    printf("in use: %ld\n", in_use);
    for (int i = 0; i < 3; i++) {
        count_free(kept[i]);
    }
    printf("in use: %ld\n", in_use);
    return 0;
}
