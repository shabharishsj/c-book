#include <stdio.h>
#include <stdlib.h>
#include "tiny.h"

struct port {
    uint32_t direction;
    uint32_t output;
};

static uint32_t clocks;
static struct port ports[2];

/* 0 or 1, or -1 if the address does not belong to a port. */
static int port_number(uint32_t address)
{
    if (address >= PORT_A && address < PORT_A + 0x0C) {
        return 0;
    }
    return address >= PORT_B && address < PORT_B + 0x0C ? 1 : -1;
}

static void check(uint32_t address)
{
    if (address % 4 != 0 || (address != CLOCK_ENABLE && port_number(address) == -1)) {
        printf("bus fault at 0x%08X\n", (unsigned)address);
        exit(1);
    }
}

static int is_awake(int port)
{
    return clocks >> (port == 0 ? 2 : 3) & 1u;
}

void write_register(uint32_t address, uint32_t value)
{
    check(address);
    if (address == CLOCK_ENABLE) {
        clocks = value;
        return;
    }

    int port = port_number(address);

    if (!is_awake(port)) {
        return;                         /* it sleeps, and hears nothing */
    }
    if ((address & 0x0F) == DIRECTION) {
        ports[port].direction = value & 0xFF;
    } else if ((address & 0x0F) == OUTPUT) {
        ports[port].output = value & 0xFF;
    }
}

uint32_t read_register(uint32_t address)
{
    check(address);
    if (address == CLOCK_ENABLE) {
        return clocks;
    }

    const struct port *p = &ports[port_number(address)];

    if (!is_awake(port_number(address))) {
        return 0;
    }
    switch (address & 0x0F) {
    case DIRECTION:
        return p->direction;
    case OUTPUT:
        return p->output;
    default:                            /* outputs can be read back */
        return p->output & p->direction;
    }
}

void show_pins(const char *title)
{
    printf("%-12s", title);
    for (int port = 0; port < 2; port++) {
        printf(" %c:", 'A' + port);
        for (int pin = 7; pin >= 0; pin--) {
            char c = '-';

            if (ports[port].direction >> pin & 1u) {
                c = ports[port].output >> pin & 1u ? 'H' : 'L';
            }
            putchar(c);
        }
    }
    printf("\n");
}
