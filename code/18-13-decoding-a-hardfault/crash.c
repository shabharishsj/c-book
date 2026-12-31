#include "crash.h"
#include "say.h"

#define CFSR  (*(volatile uint32_t *)0xE000ED28)
#define MMFAR (*(volatile uint32_t *)0xE000ED34)
#define BFAR  (*(volatile uint32_t *)0xE000ED38)
#define AIRCR (*(volatile uint32_t *)0xE000ED0C)

/* After switching on, the RAM contains anything. If one of these two numbers is
   there, we have written the note ourselves. NEW: not yet printed. */
enum { VALID = 0xC4A54ED, NEW = 0x5EE2 };
enum { MMFAR_VALID = 1u << 7, BFAR_VALID = 1u << 15 };

/* Not touched by the startup code. */
static struct crash crash __attribute__((section(".noinit")));

__attribute__((used)) static void note(const uint32_t *frame)
{
    uint32_t reason = CFSR;

    if (crash.valid != VALID && crash.valid != NEW) {
        crash.count = 0;                        /* the first one since power on */
    }
    crash.valid = NEW;
    crash.count++;
    crash.reason = reason;
    crash.address = 0;
    if (reason & BFAR_VALID) {
        crash.address = BFAR;
    } else if (reason & MMFAR_VALID) {
        crash.address = MMFAR;
    }
    crash.pc = frame[6];
    crash.lr = frame[5];
    crash.handler = frame[7] & 0x1FF;
    __asm__ volatile ("dsb");
    AIRCR = 0x05FA0004;                         /* restart, please */
    for (;;) {
        /* it takes a few cycles */
    }
}

/* Takes the place of the fault handler in the vector table. */
__attribute__((naked)) void fault(void);
__attribute__((naked)) void fault(void)
{
    __asm__ volatile ("tst lr, #4\n\t"          /* which stack? See 18-08 */
                      "ite eq\n\t"
                      "mrseq r0, msp\n\t"
                      "mrsne r0, psp\n\t"
                      "b note");
}

uint32_t crash_report(void)
{
    if (crash.valid == NEW) {
        say_number("CRASH number", crash.count);
        say_hex("  reason ", crash.reason);
        say_hex("  address", crash.address);
        say_hex("  pc     ", crash.pc);
        say_hex("  lr     ", crash.lr);
        if (crash.handler != 0) {
            say_number("  in handler", crash.handler);
        }
        crash.valid = VALID;                    /* told, but keep the count */
    }
    return crash.valid == VALID ? crash.count : 0;
}
