#include <stdio.h>
#include "port.h"

static void explain(uint32_t control)
{
    static const char *const parity[] = {"none", "not permitted!", "even", "odd"};

    printf("0x%08X: %s, send %s, receive %s, parity %s, %d stop, divided by %u\n",
           (unsigned)control,
           control & PORT_ON ? "on" : "off",
           control & PORT_SEND ? "yes" : "no",
           control & PORT_RECEIVE ? "yes" : "no",
           parity[get_field(control, PORT_PARITY_MASK, PORT_PARITY_POS)],
           control & PORT_STOP_TWO ? 2 : 1,
           (unsigned)get_field(control, PORT_DIVIDER_MASK, PORT_DIVIDER_POS));
}

int main(void)
{
    uint32_t control = 0x01382037;

    explain(control);
    control = with_field(control, PORT_PARITY_MASK, PORT_PARITY_POS, 0);
    control = with_field(control, PORT_DIVIDER_MASK, PORT_DIVIDER_POS, 3750);
    explain(control);
    control &= ~PORT_RECEIVE;
    explain(control);
    return 0;
}
