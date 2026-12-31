#include <stdint.h>
#include <stdio.h>

static uint32_t permitted[3];

/* Play the hardware: a 1 changes something, a 0 does not. */
static void write_iser(unsigned int word, uint32_t value)
{
    permitted[word] |= value;
}

static void write_icer(unsigned int word, uint32_t value)
{
    permitted[word] &= ~value;
}

static void enable(unsigned int number)
{
    write_iser(number / 32, 1u << number % 32);
}

static void disable(unsigned int number)
{
    write_icer(number / 32, 1u << number % 32);
}

int main(void)
{
    enable(5);
    enable(6);
    enable(37);
    enable(70);
    disable(6);
    for (unsigned int i = 0; i < 96; i++) {
        if (permitted[i / 32] >> i % 32 & 1u) {
            printf("%u ", i);
        }
    }
    printf("\n");
    return 0;
}
