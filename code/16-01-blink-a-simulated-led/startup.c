#include <stdint.h>

/* The first thing that runs. Explained in chapter 16-08. */
extern uint32_t stack_top, data_begin, data_end, data_source, bss_begin, bss_end;
int main(void);

void reset(void)
{
    uint32_t *from = &data_source;

    for (uint32_t *to = &data_begin; to < &data_end; to++) {
        *to = *from;
        from++;
    }
    for (uint32_t *to = &bss_begin; to < &bss_end; to++) {
        *to = 0;
    }
    main();
    for (;;) {
        /* main must not return. If it does, stay here. */
    }
}

__attribute__((section(".vectors"), used))
static const void *const vectors[] = {&stack_top, (const void *)reset};
