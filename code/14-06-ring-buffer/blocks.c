#include <stdio.h>
#include <string.h>

enum { SIZE = 8 };

struct byte_ring {
    char bytes[SIZE];
    size_t in;
    size_t out;
};

/* Puts in as many as fit. Returns how many. */
static size_t put_block(struct byte_ring *r, const char *data, size_t n)
{
    size_t room = SIZE - (r->in - r->out);
    size_t place = r->in % SIZE;

    if (n > room) {
        n = room;
    }

    size_t first = SIZE - place;        /* up to the end of the array */

    if (first > n) {
        first = n;
    }
    memcpy(r->bytes + place, data, first);
    memcpy(r->bytes, data + first, n - first);
    r->in += n;
    return n;
}

int main(void)
{
    struct byte_ring r = {.in = 6, .out = 6};
    size_t n = put_block(&r, "abcde", 5);

    printf("%zu bytes:", n);
    for (int i = 0; i < SIZE; i++) {
        printf(" %c", r.bytes[i] != '\0' ? r.bytes[i] : '.');
    }
    printf("\n%zu more\n", put_block(&r, "fghij", 5));
    return 0;
}
