#include <stdatomic.h>
#include <stdio.h>

int main(void)
{
    atomic_int x = 0;
    int data = 1;

    atomic_store_explicit(&x, 5, memory_order_relaxed);
    data = atomic_load_explicit(&x, memory_order_relaxed) + data;
    atomic_fetch_add_explicit(&x, data, memory_order_relaxed);
    printf("%d %d\n", data, atomic_load_explicit(&x, memory_order_relaxed));
    return 0;
}
