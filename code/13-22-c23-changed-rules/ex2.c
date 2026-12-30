#include <stdio.h>

#define MAYBE(type) struct maybe_##type { bool there; type value; }

static MAYBE(int) find(const int *numbers, int count, int limit)
{
    for (int i = 0; i < count; i++) {
        if (numbers[i] > limit) {
            return (MAYBE(int)){.there = true, .value = i};
        }
    }
    return (MAYBE(int)){};
}

int main(void)
{
    int numbers[] = {3, 9, 4, 12};

    for (int limit = 0; limit <= 15; limit += 5) {
        auto place = find(numbers, 4, limit);

        if (place.there) {
            printf("%d: place %d\n", limit, place.value);
        } else {
            printf("%d: nothing\n", limit);
        }
    }
    return 0;
}
