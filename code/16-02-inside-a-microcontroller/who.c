#include "say.h"

#define READ(address) (*(volatile uint32_t *)(address))

int main(void)
{
    say_hex("core   ", READ(0xE000ED00));       /* who is the core? */
    say_hex("uart   ", READ(0x40004FE0));       /* the kind of a peripheral */
    say_hex("timer  ", READ(0x40000FE0));

    READ(0x20000100) = 0xCAFE;                  /* RAM keeps what one writes */
    say_hex("ram    ", READ(0x20000100));

    say_hex("nothing", READ(0x60000000));       /* nobody lives here */
    say("never reached\n");
    return 0;
}
