#include <stdint.h>

void wait_plain(const uint32_t *status)
{
    while ((*status & 1U) == 0) {
    }
}

void wait_volatile(const volatile uint32_t *status)
{
    while ((*status & 1U) == 0) {
    }
}
