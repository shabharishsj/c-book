#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum { SLOTS = 4 };

struct handle {
    uint16_t index;
    uint16_t generation;
};

static struct {
    uint16_t generation;
    bool used;
    int value;
} slots[SLOTS];

static bool get(struct handle *h)
{
    for (uint16_t i = 0; i < SLOTS; i++) {
        if (!slots[i].used) {
            slots[i].used = true;
            *h = (struct handle){.index = i, .generation = slots[i].generation};
            return true;
        }
    }
    return false;
}

/* NULL if the handle is no longer valid */
static int *value_of(struct handle h)
{
    if (h.index >= SLOTS || !slots[h.index].used
        || slots[h.index].generation != h.generation) {
        return NULL;
    }
    return &slots[h.index].value;
}

static bool put(struct handle h)
{
    if (value_of(h) == NULL) {
        return false;
    }
    slots[h.index].used = false;
    slots[h.index].generation++;
    return true;
}

int main(void)
{
    struct handle old = {0};
    struct handle new = {0};

    if (!get(&old) || !put(old) || !get(&new)) {
        return 1;
    }
    printf("same place: %s\n", old.index == new.index ? "yes" : "no");
    printf("old handle valid: %s\n", value_of(old) != NULL ? "yes" : "no");
    printf("new handle valid: %s\n", value_of(new) != NULL ? "yes" : "no");
    printf("put the old one again: %s\n", put(old) ? "yes" : "refused");
    return 0;
}
