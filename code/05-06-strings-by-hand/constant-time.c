#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

bool same_secret(const uint8_t a[], const uint8_t b[], size_t count)
{
    unsigned int difference = 0;

    for (size_t i = 0; i < count; i++) {
        difference |= (unsigned int)(a[i] ^ b[i]);
    }
    return difference == 0;
}

int main(void)
{
    const uint8_t x[4] = {0, 17, 5, 99};
    const uint8_t y[4] = {0, 17, 5, 98};

    assert(same_secret(x, x, 4));
    assert(!same_secret(x, y, 4));
    printf("All tests passed.\n");
    return 0;
}
