#include <stdint.h>

struct uart {                       /* the registers of the serial interface */
    uint32_t status;
    uint32_t data;
};

void send_hi(struct uart *u)
{
    u->data = 'H';
    u->data = 'i';
}
