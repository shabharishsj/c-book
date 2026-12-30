#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define DEFINE_ARRAY(name, type)                                        \
    struct name {                                                       \
        type *items;                                                    \
        size_t count;                                                   \
        size_t capacity;                                                \
    };                                                                  \
    static bool name##_push(struct name *a, type value)                 \
    {                                                                   \
        if (a->count == a->capacity) {                                  \
            size_t capacity = a->capacity == 0 ? 8 : a->capacity * 2;   \
                                                                        \
            if (capacity > SIZE_MAX / sizeof(type)) {                   \
                return false;                                           \
            }                                                           \
                                                                        \
            type *items = realloc(a->items, capacity * sizeof(type));   \
                                                                        \
            if (items == NULL) {                                        \
                return false;                                           \
            }                                                           \
            a->items = items;                                           \
            a->capacity = capacity;                                     \
        }                                                               \
        a->items[a->count] = value;                                     \
        a->count++;                                                     \
        return true;                                                    \
    }

DEFINE_ARRAY(prices, double)
DEFINE_ARRAY(names, const char *)

int main(void)
{
    struct prices p = {0};
    struct names n = {0};

    if (!prices_push(&p, 9.99) || !prices_push(&p, 4.5) || !names_push(&n, "tea")) {
        return 1;
    }
    printf("%s %.2f %.2f\n", n.items[0], p.items[0], p.items[1]);
    free(p.items);
    free(n.items);
    return 0;
}
