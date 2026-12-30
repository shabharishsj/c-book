#include <stdio.h>
#include <stdlib.h>

static int alive = 0;

static int *make(int value)
{
    int *p = malloc(sizeof *p);

    if (p == NULL) {
        exit(1);
    }
    alive++;
    *p = value;
    return p;
}

static void destroy(int *p)
{
    alive--;
    free(p);
}

int main(void)
{
    int *a = make(1);
    int *b = make(2);

    destroy(a);
    a = b;
    b = make(3);
    printf("%d %d\n", *a, *b);
    destroy(a);
    destroy(b);
    printf("lost: %d\n", alive);
    return 0;
}
