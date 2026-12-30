#include <stdio.h>

#define ARRAY_SIZE(a) (sizeof (a) / sizeof (a)[0])

int main(void)
{
    const double prices[] = {1.5, 2.0, 9.9};
    const char *const names[] = {"a", "b"};

    printf("%zu %zu\n", ARRAY_SIZE(prices), ARRAY_SIZE(names));
    return 0;
}
