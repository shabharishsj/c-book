#include <stdint.h>

uint32_t message;
volatile uint32_t ready;

void send(uint32_t sum, uint32_t count);
void send(uint32_t sum, uint32_t count)
{
    message = sum / count;
    __asm__ volatile ("" : : : "memory");       /* everything above comes first */
    ready = 1;
}
