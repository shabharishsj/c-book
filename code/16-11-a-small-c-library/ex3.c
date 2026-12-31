#include <stddef.h>
#include <stdio.h>

static char heap[100];

static void *my_sbrk(ptrdiff_t bytes)
{
    static ptrdiff_t used;
    ptrdiff_t begin = used;

    if (bytes > (ptrdiff_t)sizeof heap - used) {
        return (void *)-1;
    }
    used += bytes;
    return heap + begin;
}

static void show(ptrdiff_t bytes)
{
    char *piece = my_sbrk(bytes);

    if (piece == (void *)-1) {
        printf("refused ");
    } else {
        printf("%td ", piece - heap);
    }
}

int main(void)
{
    show(60);
    show(30);
    show(60);
    show(0);
    printf("\n");
    return 0;
}
