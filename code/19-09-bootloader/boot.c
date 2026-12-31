#include "image.h"
#include "restart.h"
#include "say.h"

#define VTOR (*(volatile uint32_t *)0xE000ED08)

/* Our own tick. The bootloader does not use it. See the text. */
void systick(void);
void systick(void)
{
    say("boot: a tick that is not for me\n");
    stop();
}

/* Starts the program with this vector table, as the core does after a reset. */
__attribute__((noreturn)) static void start(const uint32_t *table)
{
    if (SET_VTOR) {
        VTOR = (uint32_t)table;
    }
    __asm__ volatile ("dsb\n\t"
                      "isb\n\t"
                      "msr msp, %0\n\t"         /* its own stack */
                      "bx %1"                   /* and off to its reset */
                      : : "r" (table[0]), "r" (table[1]));
    __builtin_unreachable();
}

int main(void)
{
    const struct header *h = (const struct header *)IMAGE_PLACE;
    static const char *const problems[] = {
        [IMAGE_GOOD] = "", [IMAGE_NONE] = "boot: there is no program\n",
        [IMAGE_SIZE] = "boot: impossible size\n",
        [IMAGE_DAMAGED] = "boot: the program is damaged\n"
    };
    enum image_state state = image_check(h);

    if (NOTE == NOTE_STAY) {
        NOTE = 0;
        say("boot: the application has asked me to stay\n");
        stop();                                 /* here, an update would begin */
    }
    if (state != IMAGE_GOOD) {
        say(problems[state]);
        stop();
    }
    say_number("boot: starting version", h->version);
    start((const uint32_t *)(IMAGE_PLACE + HEADER_SIZE));
}
