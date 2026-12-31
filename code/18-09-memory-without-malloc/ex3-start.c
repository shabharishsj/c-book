#include <stdint.h>
#include <stdio.h>

enum { WORDS = 16 };

static const uint32_t PAINT = 0xC5C5C5C5;

static int never_used(const uint32_t *stack)
{
    int count = 0;

    for (int i = 0; i < WORDS; i++) {
        if (stack[i] == PAINT) {
            count++;
        }
    }
    return count;
}

int main(void)
{
    uint32_t stack[WORDS];

    for (int i = 0; i < WORDS; i++) {
        stack[i] = PAINT;
    }
    stack[15] = 1;
    stack[14] = 2;
    stack[11] = 3;                              /* an array, only partly filled */
    stack[5] = 4;
    printf("%d words were never used\n", never_used(stack));
    return 0;
}
