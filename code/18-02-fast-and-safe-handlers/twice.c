#include "say.h"

#define NVIC_ISER (*(volatile uint32_t *)0xE000E100)
#define NVIC_ISPR (*(volatile uint32_t *)0xE000E200)

/* BROKEN - do not copy: main and the handler share the array. */
static const char *text_of(uint32_t n)
{
    static char text[6] = "00000";

    for (int i = 4; i >= 0; i--) {
        text[i] = (char)('0' + n % 10);
        n /= 10;
    }
    return text;
}

void timer0(void);
void timer0(void)
{
    const char *text = text_of(77777);

    say("handler: ");
    say(text);
    say("\n");
}

int main(void)
{
    const char *text = 0;

    NVIC_ISER = 1u << 8;
    text = text_of(12345);
    NVIC_ISPR = 1u << 8;                /* just now, an interrupt comes */
    say("main:    ");
    say(text);
    say("\n");
    return 0;
}
