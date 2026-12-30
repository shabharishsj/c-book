#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { PATTERN = 0xA5, LAST = 5 };

static unsigned char area[1000];
static size_t used = 0;

unsigned char *take(size_t size)
{
    if (size > sizeof area - used) {
        return NULL;
    }
    used += size;
    return area + sizeof area - used;
}

void give_back(size_t size)
{
    assert(size <= used);
    used -= size;
}

size_t high_water(void)
{
    size_t intact = 0;

    while (intact < sizeof area && area[intact] == PATTERN) {
        intact++;
    }
    return sizeof area - intact;
}

void work(int depth)
{
    size_t size = 50 + 10 * (size_t)depth;
    unsigned char *frame = take(size);

    assert(frame != NULL);
    memset(frame, depth, size);
    if (depth < LAST) {
        work(depth + 1);
    }
    for (size_t i = 0; i < size; i++) {
        assert(frame[i] == depth);
    }
    give_back(size);
}

int main(void)
{
    memset(area, PATTERN, sizeof area);
    work(1);
    assert(used == 0);
    printf("%zu of %zu bytes\n", high_water(), sizeof area);
    printf("%d\n", take(2000) == NULL);
    return 0;
}
