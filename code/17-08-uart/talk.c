#include "say.h"
#include "systick.h"
#include "uart.h"

static volatile uint32_t ms;

void systick(void);
void systick(void)
{
    ms++;
}

uint32_t now_ms(void);
uint32_t now_ms(void)
{
    return ms;
}

int main(void)
{
    char c = 0;
    enum uart_result r = UART_OK;

    systick_start(1000);
    if (uart_start(CLOCK, 1000000) && !uart_start(CLOCK, 2000000)) {
        say("1,000,000 baud is possible, 2,000,000 is not\n");
    }
    uart_start(CLOCK, 115200);
    uart_write("name? ", 6);
    while ((r = uart_read(&c, 500)) != UART_TIMEOUT && c != '\n') {
        if (c >= 'a' && c <= 'z') {
            c = (char)(c - 'a' + 'A');
        }
        uart_write(&c, 1);
    }
    uart_write("\n", 1);
    r = uart_read(&c, 100);
    say(r == UART_TIMEOUT ? "then nothing for 100 ms\n" : "still something\n");
    return 0;
}
