#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

bool is_over(uint32_t start, uint32_t now, uint32_t duration)
{
    return now - start >= duration;
}

void test_is_over(void)
{
    assert(!is_over(1000, 1499, 500));
    assert(is_over(1000, 1500, 500));
    assert(is_over(1000, 9999, 500));
    assert(is_over(UINT32_MAX - 9, 5, 15));
    assert(!is_over(UINT32_MAX - 9, 5, 16));
    assert(!is_over(UINT32_MAX - 9, UINT32_MAX, 15));
}

int main(void)
{
    test_is_over();
    printf("All tests passed.\n");

    uint32_t hours = UINT32_MAX / (60 * 60 * 1000);

    printf("%d days, %d hours\n", (int)(hours / 24), (int)(hours % 24));
    return 0;
}
