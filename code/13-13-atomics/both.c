#include <stdatomic.h>

atomic_int atomic_counter;
int plain_counter;

void atomic_up(void)
{
    atomic_counter++;
}

void plain_up(void)
{
    plain_counter++;
}
