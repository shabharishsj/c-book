#include <stdint.h>

struct uart {
    volatile uint32_t status;
    volatile uint32_t data;
};

void send_hi(struct uart *u)
{
    u->data = 'H';
    u->data = 'i';
}
