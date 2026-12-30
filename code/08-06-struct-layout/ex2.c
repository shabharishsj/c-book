#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static size_t round_up(size_t place, size_t n)
{
    return (place + n - 1) / n * n;
}

static size_t struct_size(const size_t *members, size_t count)
{
    size_t place = 0;
    size_t largest = 1;

    for (size_t i = 0; i < count; i++) {
        place = round_up(place, members[i]) + members[i];
        if (members[i] > largest) {
            largest = members[i];
        }
    }
    return round_up(place, largest);
}

int main(void)
{
    struct test { uint8_t a; double b; uint8_t c; uint16_t d; uint32_t e; };
    const size_t first[] = {1, 8, 1, 2, 4};
    const size_t second[] = {1, 1, 1};

    assert(struct_size(first, 5) == sizeof(struct test));
    assert(struct_size(second, 3) == 3);
    assert(struct_size(second, 0) == 0);
    printf("All tests passed.\n");
    return 0;
}
