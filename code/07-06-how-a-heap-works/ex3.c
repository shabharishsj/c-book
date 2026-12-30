#include <stdbool.h>
#include <stdio.h>

enum { WORDS = 16 };

static size_t area[WORDS];

static size_t size_of(size_t i) { return area[i] / 2; }
static bool is_used(size_t i) { return area[i] % 2 == 1; }

static void release(size_t i)
{
    area[i] = size_of(i) * 2;
}

static void join_all(void)
{
    for (size_t i = 0; i < WORDS; i += size_of(i)) {
        size_t next = i + size_of(i);

        while (!is_used(i) && next < WORDS && !is_used(next)) {
            area[i] = (size_of(i) + size_of(next)) * 2;
            next = i + size_of(i);
        }
    }
}

int main(void)
{
    size_t blocks = 0;

    area[0] = 4 * 2 + 1;
    area[4] = 4 * 2 + 1;
    area[8] = 8 * 2 + 1;

    release(0);
    release(4);
    release(8);
    join_all();

    for (size_t i = 0; i < WORDS; i += size_of(i)) {
        blocks++;
    }
    printf("%zu block of %zu\n", blocks, size_of(0));
    return 0;
}
