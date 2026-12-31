#include <stddef.h>
#include <stdio.h>

static char heap[100];

static void *my_sbrk(ptrdiff_t bytes)
{
    static char *next = heap;
    char *piece = next;

    if (bytes > heap + sizeof heap - next) {
        return (void *)-1;
    }
    next += bytes;
    return piece;
}

int main(void)
{
    const ptrdiff_t wishes[] = {40, 50, 20, 10, 0, 1};

    for (int i = 0; i < 6; i++) {
        char *piece = my_sbrk(wishes[i]);

        if (piece == (void *)-1) {
            printf("%td: refused\n", wishes[i]);
        } else {
            printf("%td: at %td\n", wishes[i], piece - heap);
        }
    }
    return 0;
}
