#include "board.h"
#include "say.h"

static void uart_start(struct uart *u, uint32_t clock, uint32_t speed)
{
    u->divider = clock / speed;
    u->control = UART_SENDER;
}

static void uart_send(struct uart *u, const char *text)
{
    for (; *text != '\0'; text++) {
        while (u->state & UART_FULL) {
            /* wait until there is room */
        }
        u->data = (unsigned char)*text;
    }
}

int main(void)
{
    struct uart *const ports[] = {UART0, UART1};

    for (int i = 0; i < 2; i++) {
        uart_start(ports[i], 25000000, 115200);
    }
    uart_send(ports[0], "for the screen\n");
    uart_send(ports[1], "for the printer\n");
    return 0;
}
