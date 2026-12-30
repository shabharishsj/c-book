#include <stdint.h>

uint32_t place[2];              /* the present message, and the next one */
volatile int ready;

void publish(uint32_t x)
{
    place[0] = x;
    ready = 1;                  /* place[0] may be taken now */
    place[1] = x;               /* and only then the next one */
}
