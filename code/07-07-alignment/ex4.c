#include <stdio.h>

size_t place_for(size_t *used, size_t size, size_t alignment)
{
    size_t place = (*used + alignment - 1) / alignment * alignment;

    *used = place + size;
    return place;
}

int main(void)
{
    const char *names[] = {"char", "double", "char", "int", "short"};
    const size_t sizes[] = {1, 8, 1, 4, 2};
    size_t used = 0;
    size_t sum = 0;

    for (int i = 0; i < 5; i++) {
        /* for these types, the alignment is equal to the size */
        printf("%-6s at %zu\n", names[i], place_for(&used, sizes[i], sizes[i]));
        sum += sizes[i];
    }
    printf("%zu bytes used, %zu of them gaps\n", used, used - sum);
    return 0;
}
