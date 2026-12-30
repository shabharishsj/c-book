#include <stdio.h>
#include <stdlib.h>
#include <time.h>

enum { N = 1000000 };

struct node {
    int value;
    struct node *next;
};

static double ms_since(clock_t start)
{
    return 1000.0 * (double)(clock() - start) / CLOCKS_PER_SEC;
}

int main(void)
{
    int *array = malloc(N * sizeof *array);
    struct node *nodes = malloc(N * sizeof *nodes);

    if (array == NULL || nodes == NULL) {
        free(array);
        free(nodes);
        return 1;
    }
    for (int i = 0; i < N; i++) {
        /* 7919 and N have no common divisor, so each place comes once */
        int here = (int)((long long)i * 7919 % N);
        int next = (int)((long long)(i + 1) * 7919 % N);

        array[i] = 1;
        nodes[here].value = 1;
        nodes[here].next = i + 1 < N ? &nodes[next] : NULL;
    }

    long long sum = 0;
    clock_t start = clock();

    for (int i = 0; i < N; i++) {
        sum += array[i];
    }
    printf("array: %6.2f ms\n", ms_since(start));

    start = clock();
    for (const struct node *n = &nodes[0]; n != NULL; n = n->next) {
        sum += n->value;
    }
    printf("list:  %6.2f ms\n", ms_since(start));
    printf("%lld\n", sum);
    free(array);
    free(nodes);
    return 0;
}
