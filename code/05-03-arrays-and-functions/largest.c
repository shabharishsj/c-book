#include <assert.h>
#include <stdio.h>

/* Hands back the index of the largest element. count must be above 0. */
size_t index_of_largest(const int list[], size_t count)
{
    size_t best = 0;

    assert(count > 0);
    for (size_t i = 1; i < count; i++) {
        if (list[i] > list[best]) {
            best = i;
        }
    }
    return best;
}

int main(void)
{
    int frost[] = {-7, -3, -12, -5};
    size_t where = index_of_largest(frost, 4);

    printf("warmest: %d, on day %zu\n", frost[where], where + 1);
    return 0;
}
