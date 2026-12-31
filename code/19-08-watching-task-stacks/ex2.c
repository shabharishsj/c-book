#include <stdint.h>
#include <stdio.h>

enum { WORDS = 16 };

#define PATTERN 0xA5A5A5A5u

static size_t words_left(const uint32_t stack[], size_t words)
{
    size_t n = 0;

    while (n < words && stack[n] == PATTERN) {
        n++;
    }
    return n;
}

int main(void)
{
    uint32_t stack[WORDS];

    for (int i = 0; i < WORDS; i++) {
        stack[i] = PATTERN;
    }
    printf("%zu\n", words_left(stack, WORDS));
    stack[15] = 1;
    stack[14] = 2;
    printf("%zu\n", words_left(stack, WORDS));
    stack[6] = 3;                       /* the words between are part of an array */
    printf("%zu\n", words_left(stack, WORDS));
    stack[0] = 4;
    printf("%zu\n", words_left(stack, WORDS));
    return 0;
}
