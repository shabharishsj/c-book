#include "events.h"
#include "say.h"

#define NVIC_ISER (*(volatile uint32_t *)0xE000E100)
#define NVIC_ISPR (*(volatile uint32_t *)0xE000E200)

void timer0(void);
void timer0(void)                               /* plays the button */
{
    event_put(EVENT_BUTTON, 2);
}

void timer1(void);
void timer1(void)                               /* plays the serial port */
{
    event_put(EVENT_CHARACTER, 'x');
}

int main(void)
{
    struct event e = {0};

    NVIC_ISER = 3u << 8;                        /* 8 and 9 */
    NVIC_ISPR = 1u << 9;                        /* a character ... */
    NVIC_ISPR = 1u << 8;                        /* ... then a button */
    NVIC_ISPR = 1u << 9;                        /* ... another character */
    while (event_get(&e)) {
        switch (e.kind) {
        case EVENT_BUTTON:
            say_number("button", e.value);
            break;
        case EVENT_CHARACTER:
            say_number("character", e.value);
            break;
        case EVENT_MEASURED:
            say_number("measured", e.value);
            break;
        }
    }
    say_number("lost", event_lost());
    return 0;
}
