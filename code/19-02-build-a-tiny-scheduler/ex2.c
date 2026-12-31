#include <stdint.h>
#include <stdio.h>

enum { WORDS = 20, THUMB = 1u << 24 };

/* Returns the index of the saved stack pointer. */
static uint32_t prepare(uint32_t stack[], uint32_t words, uint32_t pc, uint32_t lr)
{
    uint32_t sp = words;

    stack[--sp] = THUMB;
    stack[--sp] = pc;
    stack[--sp] = lr;
    for (int i = 0; i < 13; i++) {
        stack[--sp] = 0;
    }
    return sp;
}

int main(void)
{
    uint32_t stack[WORDS];

    for (uint32_t i = 0; i < WORDS; i++) {
        stack[i] = 0xAAAAAAAA;                  /* so that we see what is written */
    }

    uint32_t sp = prepare(stack, WORDS, 0x1234, 0x5678);

    printf("sp is %u\n", (unsigned int)sp);
    for (uint32_t i = 0; i < WORDS; i++) {
        printf("%2u: %08x\n", (unsigned int)i, (unsigned int)stack[i]);
    }
    return 0;
}
