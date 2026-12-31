#include "say.h"

#define SYSTICK_LOAD (*(volatile uint32_t *)0xE000E014)
#define UART1_CONTROL (*(volatile uint32_t *)0x40005008)

int main(void)
{
    SYSTICK_LOAD = 0xFFFFFFFF;
    say_hex("SysTick LOAD ", SYSTICK_LOAD);
    UART1_CONTROL = 0xFFFFFFFF;
    say_hex("UART1 CONTROL", UART1_CONTROL);
    return 0;
}
