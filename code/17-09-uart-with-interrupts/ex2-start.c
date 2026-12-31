#include <stdbool.h>
#include <stdio.h>

enum { SIZE = 16 };

static char ring[SIZE];
static unsigned int in;
static unsigned int out;
static bool sending;

static bool hardware_busy;

static void hardware_send(char c)
{
    printf("%s%c", hardware_busy ? "(too early!)" : "", c);
    hardware_busy = true;
}

/* Called when the hardware has finished a byte. */
static void handler(void)
{
    /* TODO */
}

static void serial_write(const char *text)
{
    /* TODO */
    (void)text;
    (void)ring;
    (void)in;
    (void)out;
    (void)hardware_send;
}

static void time_passes(int bytes)
{
    for (int i = 0; i < bytes && hardware_busy; i++) {
        hardware_busy = false;
        handler();
    }
}

int main(void)
{
    serial_write("one ");
    time_passes(2);
    serial_write("two ");
    time_passes(100);
    serial_write("three");
    time_passes(100);
    printf("\n%s\n", sending || hardware_busy ? "still busy" : "idle");
    return 0;
}
