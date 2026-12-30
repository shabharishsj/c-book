#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct packet {
    uint8_t kind;
    size_t size;
    uint8_t data[];
};

/* The caller frees the result with free. NULL if there is no memory. */
static struct packet *packet_new(uint8_t kind, const void *data, size_t size)
{
    struct packet *p = NULL;

    if (size > SIZE_MAX - sizeof *p) {
        return NULL;
    }
    p = malloc(sizeof *p + size);
    if (p == NULL) {
        return NULL;
    }
    p->kind = kind;
    p->size = size;
    if (size > 0) {
        memcpy(p->data, data, size);
    }
    return p;
}

static unsigned int packet_sum(const struct packet *p)
{
    unsigned int sum = 0;

    for (size_t i = 0; i < p->size; i++) {
        sum += p->data[i];
    }
    return sum;
}

int main(void)
{
    const uint8_t bytes[] = {200, 100, 55};
    struct packet *p = packet_new(7, bytes, sizeof bytes);
    struct packet *empty = packet_new(1, NULL, 0);

    if (p != NULL && empty != NULL) {
        assert(p->kind == 7 && p->size == 3);
        assert(packet_sum(p) == 355);
        assert(packet_sum(empty) == 0);
        printf("All tests passed.\n");
    }
    free(p);
    free(empty);
    return 0;
}
