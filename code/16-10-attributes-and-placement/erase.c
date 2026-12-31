#include "say.h"

#define UART_DATA  (*(volatile uint32_t *)0x40004000)
#define UART_STATE (*(volatile uint32_t *)0x40004004)

#define RAM_CODE __attribute__((section(".ramfunc"), noinline))

extern uint32_t flash_begin[];          /* from the linker script */
extern uint32_t flash_end[];

RAM_CODE static void erase_all(void)
{
    for (volatile uint32_t *p = flash_begin; p < flash_end; p++) {
        *p = 0xFFFFFFFF;
    }
    while (UART_STATE & 1u) {
        /* wait until there is room */
    }
    UART_DATA = '!';
    /* The same as stop(). But stop() was in the flash. */
    __asm__ volatile ("mov r0, #0x18\n"
                      "ldr r1, =0x20026\n"
                      "bkpt 0xAB" : : : "r0", "r1", "memory");
}

int main(void)
{
    say("erasing everything\n");
    erase_all();
    return 0;
}
