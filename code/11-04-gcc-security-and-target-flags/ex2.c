#include <assert.h>
#include <stddef.h>
#include <stdio.h>

static void *my_memset(void *target, int value, size_t count)
{
    unsigned char *bytes = target;

    for (size_t i = 0; i < count; i++) {
        bytes[i] = (unsigned char)value;
    }
    return target;
}

static int my_memcmp(const void *a, const void *b, size_t count)
{
    const unsigned char *left = a;
    const unsigned char *right = b;

    for (size_t i = 0; i < count; i++) {
        if (left[i] != right[i]) {
            return left[i] < right[i] ? -1 : 1;
        }
    }
    return 0;
}

int main(void)
{
    unsigned char bytes[5] = {1, 2, 3, 4, 5};

    assert(my_memset(bytes, 0, 3) == bytes);
    assert(bytes[0] == 0 && bytes[2] == 0 && bytes[3] == 4);
    my_memset(bytes, 0x1FF, 1);             /* only the lowest byte counts */
    assert(bytes[0] == 0xFF && bytes[1] == 0);

    assert(my_memcmp("abc", "abd", 2) == 0);
    assert(my_memcmp("abc", "abd", 3) < 0);
    assert(my_memcmp("\xF0", "\x10", 1) > 0);
    assert(my_memcmp("x", "y", 0) == 0);
    printf("All tests passed.\n");
    return 0;
}
