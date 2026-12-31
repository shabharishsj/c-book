#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define VERSION "lamp 1.4"

#define UART_DATA    (*(volatile uint32_t *)0x40004000)
#define UART_STATE   (*(volatile uint32_t *)0x40004004)
#define UART_CONTROL (*(volatile uint32_t *)0x40004008)
#define UART_DIVIDER (*(volatile uint32_t *)0x40004010)
#define LEDS         (*(volatile uint32_t *)0x40028000)

enum { SENDER_FULL = 1u << 0, HAS_BYTE = 1u << 1 };     /* bits of UART_STATE */
enum { SENDER_ON = 1u << 0, RECEIVER_ON = 1u << 1 };    /* bits of UART_CONTROL */

static void answer(const char *text)
{
    for (; *text != '\0'; text++) {
        while (UART_STATE & SENDER_FULL) {
            /* wait until there is room */
        }
        UART_DATA = (unsigned char)*text;
    }
}

static bool same(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

/* Waits for a whole line. What does not fit is dropped. */
static void read_line(char *line, size_t size)
{
    size_t length = 0;

    for (;;) {
        while (!(UART_STATE & HAS_BYTE)) {
            /* nothing there yet */
        }
        char c = (char)UART_DATA;

        if (c == '\n') {
            line[length] = '\0';
            return;
        }
        if (length + 1 < size) {
            line[length] = c;
            length++;
        }
    }
}

int main(void)
{
    char line[20];

    UART_DIVIDER = 217;                 /* 25 MHz / 115200 */
    UART_CONTROL = SENDER_ON | RECEIVER_ON;
    answer("ready\n");
    for (;;) {
        read_line(line, sizeof line);
        if (same(line, "version")) {
            answer(VERSION "\n");
        } else if (same(line, "lamp 1")) {
            LEDS |= 1u;
            answer("ok\n");
        } else if (same(line, "lamp 0")) {
            LEDS &= ~1u;
            answer("ok\n");
        } else if (same(line, "lamp?")) {
            answer(LEDS & 1u ? "on\n" : "off\n");
        } else {
            answer("unknown\n");
        }
    }
}
