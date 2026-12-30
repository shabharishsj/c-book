#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { SLOTS = 8, SLOT_BYTES = 32, PATTERN = 0xA5 };

union slot {
    union slot *next;
    unsigned char bytes[SLOT_BYTES];
};

static union slot slots[SLOTS];
static union slot *first;

static bool is_free(const union slot *s)
{
    for (const union slot *f = first; f != NULL; f = f->next) {
        if (f == s) {
            return true;
        }
    }
    return false;
}

static bool belongs_to_pool(const void *block)
{
    for (int i = 0; i < SLOTS; i++) {
        if (block == (const void *)&slots[i]) {
            return true;
        }
    }
    return false;
}

static void pool_put(void *block)
{
    assert(belongs_to_pool(block));

    union slot *s = block;

    assert(!is_free(s));                            /* given back twice? */
    memset(s->bytes, PATTERN, sizeof s->bytes);
    s->next = first;
    first = s;
}

static void *pool_get(void)
{
    union slot *s = first;

    if (s == NULL) {
        return NULL;
    }
    first = s->next;
    for (size_t i = sizeof s->next; i < sizeof s->bytes; i++) {
        assert(s->bytes[i] == PATTERN);             /* written after giving back? */
    }
    return s;
}

int main(void)
{
    for (int i = 0; i < SLOTS; i++) {
        pool_put(&slots[i]);
    }

    unsigned char *a = pool_get();

    assert(a != NULL);
    printf("a fresh block contains %02x\n", a[20]);
    pool_put(a);
    printf("all checks passed\n");
    return 0;
}
