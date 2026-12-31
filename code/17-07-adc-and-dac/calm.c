#include <stdio.h>
#include <stdlib.h>

enum { COUNT = 5 };

static int average(const int *v)
{
    int sum = 0;

    for (int i = 0; i < COUNT; i++) {
        sum += v[i];
    }
    return (sum + COUNT / 2) / COUNT;
}

static int by_value(const void *a, const void *b)
{
    return *(const int *)a - *(const int *)b;
}

/* The one in the middle after sorting. */
static int median(const int *v)
{
    int copy[COUNT];

    for (int i = 0; i < COUNT; i++) {
        copy[i] = v[i];
    }
    qsort(copy, COUNT, sizeof copy[0], by_value);
    return copy[COUNT / 2];
}

int main(void)
{
    const int calm[COUNT] = {931, 933, 930, 931, 932};
    const int spike[COUNT] = {931, 933, 3900, 931, 932};

    printf("calm:  average %d, median %d\n", average(calm), median(calm));
    printf("spike: average %d, median %d\n", average(spike), median(spike));
    return 0;
}
