#include <stdint.h>

extern uint32_t stack_top;
extern uint32_t data_begin;
extern uint32_t bss_end;
int main(void);
void stop(void);

void reset(void)
{
    /* The RAM of a real chip contains random numbers after switching on.
       In QEMU, it contains zeros. So we write some nonsense ourselves. */
    for (volatile uint32_t *p = &data_begin; p < &bss_end; p++) {
        *p = 0xA5A5A5A5;
    }
    main();
    stop();
}

__attribute__((section(".vectors"), used))
static const void *const vectors[] = {&stack_top, (const void *)reset};
