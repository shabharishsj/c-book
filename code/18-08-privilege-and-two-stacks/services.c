#include "say.h"
#include "services.h"

#define LEDS (*(volatile uint32_t *)0x40028000)

extern volatile uint32_t ticks;

/* frame: the eight registers that the core has saved. */
__attribute__((used)) static void serve(uint32_t *frame)
{
    const uint8_t *behind = (const uint8_t *)frame[6];
    uint8_t number = behind[-2];                /* the number in the svc instruction */

    switch (number) {
    case 1:
        frame[0] = ticks;                       /* this becomes r0 */
        break;
    case 2:
        if (frame[0] <= 3) {                    /* the board has two lamps */
            LEDS = frame[0];
            frame[0] = 1;
        } else {
            frame[0] = 0;
        }
        break;
    default:
        say_number("no such service:", number);
        stop();
    }
}

/* Finds out which stack was used, and passes on the address of the frame. */
__attribute__((naked)) void svc(void);
__attribute__((naked)) void svc(void)
{
    __asm__ volatile ("tst lr, #4\n\t"          /* bit 2: the second stack? */
                      "ite eq\n\t"
                      "mrseq r0, msp\n\t"
                      "mrsne r0, psp\n\t"
                      "b serve");               /* a jump, not a call */
}
