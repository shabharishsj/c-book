#include "port.h"

#define PORT_CONTROL (*(volatile uint32_t *)0x40013800)

void set_divider(uint32_t divider)
{
    PORT_CONTROL = with_field(PORT_CONTROL, PORT_DIVIDER_MASK, PORT_DIVIDER_POS, divider);
}
