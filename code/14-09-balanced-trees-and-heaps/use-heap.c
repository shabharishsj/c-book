#include <stdio.h>
#include "heap.h"

int main(void)
{
    const int values[] = {9, 5, 8, 2, 7, 3};
    struct heap h = {.count = 0};
    int value = 0;

    for (int i = 0; i < 6; i++) {
        heap_put(&h, values[i]);
        for (int k = 0; k < h.count; k++) {
            printf("%d ", h.items[k]);
        }
        printf("\n");
    }
    printf("out: ");
    while (heap_take(&h, &value)) {
        printf("%d ", value);
    }
    printf("\n");
    return 0;
}
