#include "say.h"
#include "serial.h"
#include "systick.h"

static volatile uint32_t ms;

void systick(void);
void systick(void)
{
    ms++;
}

static void be_busy(uint32_t duration)
{
    uint32_t start = ms;

    while (ms - start < duration) {
        /* draw a display, for example */
    }
}

static size_t length(const char *text)
{
    size_t n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

static void print(const char *text)
{
    serial_write(text, length(text));
}

int main(void)
{
    uint32_t before = 0;
    char c = 0;

    systick_start(1000);
    serial_start(CLOCK, 115200);

    before = ms;
    print("this line was put into the ring in one go\n");
    if (ms - before <= 1) {
        print("and main did not wait for it\n");
    }
    be_busy(500);                               /* nobody asks for characters */
    print("arrived meanwhile: ");
    while (serial_read(&c)) {
        serial_write(&c, 1);
    }
    print(serial_lost() == 0 ? "nothing lost\n" : "something lost\n");
    serial_flush();
    return 0;
}
