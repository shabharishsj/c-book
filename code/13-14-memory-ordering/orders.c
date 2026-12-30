#include <stdatomic.h>

int data;
atomic_int ready;

void publish_relaxed(int value)
{
    data = value;
    atomic_store_explicit(&ready, 1, memory_order_relaxed);
}

void publish_release(int value)
{
    data = value;
    atomic_store_explicit(&ready, 1, memory_order_release);
}
