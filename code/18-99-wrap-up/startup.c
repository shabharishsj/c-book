#include <stdint.h>

extern uint32_t stack_top;
extern uint32_t data_source;
extern uint32_t data_begin;
extern uint32_t data_end;
extern uint32_t bss_begin;
extern uint32_t bss_end;

int main(void);

/* Semihosting: ends the experiment. A finished device would restart here. */
_Noreturn static void stop(void)
{
    register int request __asm__("r0") = 0x18;
    register int reason __asm__("r1") = 0x20026;

    __asm__ volatile ("bkpt 0xAB" : "+r" (request) : "r" (reason) : "memory");
    for (;;) {
        /* without a debugger, we stay here */
    }
}

_Noreturn void reset(void);
_Noreturn void reset(void)
{
    const uint32_t *from = &data_source;

    for (uint32_t *to = &data_begin; to < &data_end; to++) {
        *to = *from;
        from++;
    }
    for (uint32_t *to = &bss_begin; to < &bss_end; to++) {
        *to = 0;
    }
    main();
    stop();
}

void unexpected(void);
void unexpected(void)
{
    for (;;) {
        /* stay here, so that the debugger can find us */
    }
}

/* assert calls this function of the library. Ours is much smaller. */
_Noreturn void __assert_func(const char *file, int line, const char *function,
                             const char *condition);
_Noreturn void __assert_func(const char *file, int line, const char *function,
                             const char *condition)
{
    (void)file;
    (void)line;
    (void)function;
    (void)condition;
    for (;;) {
        /* the debugger shows who has called us */
    }
}

__attribute__((weak, alias("unexpected"))) void nmi(void);
__attribute__((weak, alias("unexpected"))) void fault(void);
__attribute__((weak, alias("unexpected"))) void svc(void);
__attribute__((weak, alias("unexpected"))) void pendsv(void);
__attribute__((weak, alias("unexpected"))) void systick(void);
__attribute__((weak, alias("unexpected"))) void uart0_receive(void);

__attribute__((section(".vectors"), used))
static const union {
    const void *stack;
    void (*function)(void);
} vectors[16 + 32] = {
    [0] = {.stack = &stack_top}, [1] = {.function = reset},
    [2] = {.function = nmi}, [3] = {.function = fault},
    [4] = {.function = fault}, [5] = {.function = fault}, [6] = {.function = fault},
    [11] = {.function = svc}, [14] = {.function = pendsv}, [15] = {.function = systick},
    [16 + 0] = {.function = uart0_receive}
};
