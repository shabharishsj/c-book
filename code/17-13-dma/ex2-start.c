#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "dma.h"

enum { SIZE = 16 };

static volatile char uart_data;
static struct dma d;
static char buffer[SIZE];
static bool busy;

static bool send(const char *text)
{
    /* TODO */
    (void)text;
    (void)buffer;
    (void)busy;
    return false;
}

static void handler(void)
{
    /* TODO */
}

/* The UART has room for one more character. */
static void uart_step(void)
{
    uart_data = '\0';
    dma_request(&d);
    if (uart_data != '\0') {
        putchar(uart_data);
    }
    handler();
}

int main(void)
{
    char text[20] = "first ";

    printf("%d", send(text));
    strcpy(text, "XXXXXX");                     /* must not matter */
    uart_step();
    printf("%d", send("too early "));
    for (int i = 0; i < 20; i++) {
        uart_step();
    }
    printf("%d", send("second"));
    for (int i = 0; i < 20; i++) {
        uart_step();
    }
    printf("%d\n", send("much too long for this buffer"));
    return 0;
}
