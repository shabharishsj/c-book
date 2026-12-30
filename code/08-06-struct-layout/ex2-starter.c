#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static size_t struct_size(const size_t *members, size_t count)
{
    /* your code here */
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
