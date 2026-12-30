#include <stdio.h>
#include "heap.h"

int main(void)
{
    struct heap h = {.count = 0};

    heap_put(&h, 6);
    heap_put(&h, 4);
    heap_put(&h, 8);
    heap_put(&h, 1);
    for (int i = 0; i < h.count; i++) {
        printf("%d ", h.items[i]);
    }
    printf("\n");
    return 0;
}
