#include <stdint.h>

uint32_t message;                       /* not volatile: BROKEN - do not copy */
volatile uint32_t ready;

void send(uint32_t sum, uint32_t count);
void send(uint32_t sum, uint32_t count)
{
    message = sum / count;
    ready = 1;                          /* from now on, the handler may read it */
}
