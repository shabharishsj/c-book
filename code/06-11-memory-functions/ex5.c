#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { SIZE = 10 };

void move_bytes(void *to, const void *from, size_t n)
{
    unsigned char *t = to;
    const unsigned char *f = from;

    if ((uintptr_t)t < (uintptr_t)f) {
        for (size_t i = 0; i < n; i++) {
            t[i] = f[i];
        }
    } else {
        for (size_t i = n; i > 0; i--) {
            t[i - 1] = f[i - 1];
        }
    }
}

int main(void)
{
    int tests = 0;

    for (size_t from = 0; from <= SIZE; from++) {
        for (size_t to = 0; to <= SIZE; to++) {
            for (size_t n = 0; from + n <= SIZE && to + n <= SIZE; n++) {
                char a[SIZE + 1] = "0123456789";
                char b[SIZE + 1] = "0123456789";

                memmove(a + to, a + from, n);
                move_bytes(b + to, b + from, n);
                assert(memcmp(a, b, sizeof a) == 0);
                tests++;
            }
        }
    }
    printf("%d combinations tested\n", tests);
    return 0;
}
