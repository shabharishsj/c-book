#include <stdatomic.h>
#include <stdint.h>

void set_bits(_Atomic uint32_t *word, uint32_t bits)
{
    atomic_fetch_or_explicit(word, bits, memory_order_relaxed);
}
