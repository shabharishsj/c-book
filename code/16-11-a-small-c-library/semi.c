#include "say.h"

/* Asks the debugger. Without one, this is a crash. */
static int ask_debugger(int request, const void *argument)
{
    register int r0 __asm__("r0") = request;
    register const void *r1 __asm__("r1") = argument;

    __asm__ volatile ("bkpt 0xAB" : "+r" (r0) : "r" (r1) : "memory");
    return r0;
}

int main(void)
{
    say("this comes through the serial port\n");
    ask_debugger(4, "this comes through the debugger\n");
    say("still running\n");
    return 0;
}
