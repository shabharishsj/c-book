#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* alignment: a power of two, at least 8. Free with my_aligned_free. */
void *my_aligned_alloc(size_t alignment, size_t size)
{
    size_t extra = alignment - 1 + sizeof(void *);

    if (size > SIZE_MAX - extra) {
        return NULL;
    }

    unsigned char *raw = malloc(size + extra);

    if (raw == NULL) {
        return NULL;
    }

    uintptr_t first = (uintptr_t)raw + sizeof(void *);
    uintptr_t aligned = (first + alignment - 1) & ~((uintptr_t)alignment - 1);
    unsigned char *result = raw + (aligned - (uintptr_t)raw);

    memcpy(result - sizeof(void *), &raw, sizeof(void *));
    return result;
}

void my_aligned_free(void *p)
{
    unsigned char *raw = NULL;

    if (p == NULL) {
        return;
    }
    memcpy(&raw, (unsigned char *)p - sizeof(void *), sizeof raw);
    free(raw);
}

int main(void)
{
    const size_t alignments[] = {16, 64, 256, 4096};
    int pieces = 0;

    for (int k = 0; k < 4; k++) {
        for (int i = 0; i < 5; i++) {
            unsigned char *p = my_aligned_alloc(alignments[k], 100);

            if (p == NULL) {
                return 1;
            }
            assert((uintptr_t)p % alignments[k] == 0);
            memset(p, i, 100);
            assert(p[0] == i && p[99] == i);
            my_aligned_free(p);
            pieces++;
        }
    }
    printf("%d pieces, all aligned.\n", pieces);
    return 0;
}
