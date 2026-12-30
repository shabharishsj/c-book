#include <stdbool.h>
#include <stdio.h>

enum { WORDS = 32 };

static size_t size_of(size_t header)
{
    return header / 2;
}

static bool is_used(size_t header)
{
    return header % 2 == 1;
}

void heap_statistics(const size_t area[], size_t *all_free, size_t *largest)
{
    *all_free = 0;
    *largest = 0;
    for (size_t i = 0; i < WORDS; i += size_of(area[i])) {
        if (is_used(area[i])) {
            continue;
        }
        *all_free += size_of(area[i]);
        if (size_of(area[i]) > *largest) {
            *largest = size_of(area[i]);
        }
    }
}

int main(void)
{
    size_t area[WORDS] = {0};
    size_t all_free = 0;
    size_t largest = 0;

    area[0] = 4 * 2 + 1;      /* 4 words, used */
    area[4] = 8 * 2;          /* 8 words, free */
    area[12] = 8 * 2 + 1;     /* 8 words, used */
    area[20] = 12 * 2;        /* 12 words, free */

    heap_statistics(area, &all_free, &largest);
    printf("free %zu, largest %zu\n", all_free, largest);
    return 0;
}
