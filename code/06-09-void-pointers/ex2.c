#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

bool same_bytes(const void *a, const void *b, size_t size)
{
    const unsigned char *x = a;
    const unsigned char *y = b;

    for (size_t i = 0; i < size; i++) {
        if (x[i] != y[i]) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    int x[3] = {1, 2, 3};
    int y[3] = {1, 2, 3};
    int z[3] = {1, 2, 4};
    char s[] = "abcdef";

    assert(same_bytes(x, y, sizeof x));
    assert(!same_bytes(x, z, sizeof x));
    assert(same_bytes(x, z, 2 * sizeof x[0]));
    assert(same_bytes(s, "abcxyz", 3));
    assert(same_bytes(x, z, 0));
    printf("All tests passed.\n");
    return 0;
}
