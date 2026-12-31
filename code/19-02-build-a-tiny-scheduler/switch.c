#include "say.h"
#include "switch.h"

#define ICSR (*(volatile uint32_t *)0xE000ED04)
#define PENDSV_PRIORITY (*(volatile uint8_t *)0xE000ED22)

enum { PENDSV_SET = 1u << 28, THUMB = 1u << 24 };

static uint32_t *saved[2];              /* where the registers of each task are */
static int current = -1;                /* nobody is running yet */

/* The function of a task must never end. If it does, we come here. */
static void ended(void)
{
    say("a task has ended\n");
    stop();
}

void prepare(int number, void (*function)(void), uint32_t *stack, uint32_t words)
{
    uint32_t *sp = stack + words;               /* a stack begins at its upper end */

    *--sp = THUMB;                              /* xpsr */
    *--sp = (uint32_t)function;                 /* pc: here it goes on */
    *--sp = (uint32_t)ended;                    /* lr */
    for (int i = 0; i < 13; i++) {
        *--sp = 0;                              /* r12, r3 to r0, r11 to r4 */
    }
    saved[number] = sp;
}

/* Is called by pendsv. Notes the old stack pointer, and returns the new one. */
__attribute__((used)) static uint32_t *next_stack(uint32_t *old)
{
    if (current >= 0) {
        saved[current] = old;
    }
    current = current == 0 ? 1 : 0;
    return saved[current];
}

void pendsv(void);
__attribute__((naked)) void pendsv(void)
{
    __asm__ volatile ("mrs r0, psp\n\t"
                      "stmdb r0!, {r4-r11}\n\t"     /* store the other eight */
                      "bl next_stack\n\t"
                      "ldmia r0!, {r4-r11}\n\t"     /* load those of the new task */
                      "msr psp, r0\n\t"
                      "mvn lr, #2\n\t"              /* 0xFFFFFFFD: thread mode, PSP */
                      "bx lr");
}

void change(void)
{
    ICSR = PENDSV_SET;
    __asm__ volatile ("dsb\n\tisb");
}

void start(void)
{
    /* The very first time, there is no old task. pendsv stores eight
       registers all the same, so give it a place for them. */
    static uint32_t nowhere[8];

    PENDSV_PRIORITY = 255;
    __asm__ volatile ("msr psp, %0" : : "r" (nowhere + 8));
    change();
}
