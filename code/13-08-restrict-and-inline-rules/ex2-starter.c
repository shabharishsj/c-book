#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static bool overlap(const void *a, size_t a_size, const void *b, size_t b_size)
{
    /* your code here */
    return false;
}

int main(void)
{
    int v[10] = {0};
    size_t five = 5 * sizeof v[0];

    printf("%d\n", overlap(v, five, v + 5, five));
    printf("%d\n", overlap(v, five, v + 4, five));
    printf("%d\n", overlap(v + 4, five, v, five));
    printf("%d\n", overlap(v, sizeof v, v + 3, sizeof v[0]));
    printf("%d\n", overlap(v, five, v + 2, 0));
    return 0;
}
