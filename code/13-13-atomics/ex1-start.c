#include <stdatomic.h>
#include <stdio.h>

int main(void)
{
    atomic_int x = 10;
    int expected = 10;

    printf("%d\n", atomic_fetch_add(&x, 5));
    printf("%d\n", atomic_exchange(&x, 7));
    printf("%d\n", atomic_compare_exchange_strong(&x, &expected, 99));
    printf("%d %d\n", atomic_load(&x), expected);
    return 0;
}
