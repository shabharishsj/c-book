#include "mpu.h"
#include "say.h"

enum { ROOM = 1024, STACK_WORDS = 160 };

/* Everything that belongs to the display: 1024 bytes, at a multiple of 1024. */
static struct {
    uint32_t stack[STACK_WORDS];
    char screen[ROOM - STACK_WORDS * 4];
} display __attribute__((aligned(1024)));

_Static_assert(sizeof display == ROOM, "must fill the region exactly");

static volatile uint32_t motor_speed = 1500;

void fault(void);
void fault(void)
{
    uint32_t reason = *(volatile uint32_t *)0xE000ED28;

    if (reason & 1u << 7) {
        uint32_t address = *(volatile uint32_t *)0xE000ED34;

        say(address == (uint32_t)&motor_speed ? "STOPPED: hands off the motor\n"
                                              : "STOPPED somewhere else\n");
    }
    say_number("the motor is still running at", motor_speed);
    stop();
}

/* Runs without privileges, on its own stack. */
__attribute__((noinline)) static void draw(void)
{
    display.screen[0] = 'A';
    say("display: my own memory is allowed\n");
    motor_speed = 0;                            /* BROKEN: a wrong write */
    say("nobody gets here\n");
}

__attribute__((naked, noinline)) static void run_locked(uint32_t *top, void (*function)(void))
{
    __asm__ volatile ("msr psp, r0\n\t"
                      "movs r0, #3\n\t"         /* second stack, no privileges */
                      "msr control, r0\n\t"
                      "isb\n\t"
                      "bx r1");
    (void)top;
    (void)function;
}

int main(void)
{
    bool ok = mpu_region(0, 0x00000000, 64 * 1024, MPU_READ_READ, true)
              && mpu_region(1, (uint32_t)&display, ROOM, MPU_ALL_ALL, false)
              && mpu_region(2, 0x40004000, 4096, MPU_ALL_ALL, false);

    say(ok ? "rules are set\n" : "impossible rules\n");
    mpu_start();
    run_locked(display.stack + STACK_WORDS, draw);
    return 0;
}
