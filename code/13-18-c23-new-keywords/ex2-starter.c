#include <stdint.h>
#include <stdio.h>

struct message {
    uint8_t flags;
    uint8_t length;
    uint16_t number;
};

/* 1. check while compiling: the structure has 4 bytes */

/* 2. a mask with the two highest of 8 bits, in binary */
#define URGENT 0

/* 3. ninety-six thousand, easy to read */
#define SPEED 0

int main(void)
{
    struct message m = {.flags = 0xFF, .length = 9, .number = 77};
    const char *text = "old";

    /* 4. set m completely to zero, with one assignment */
    /* 5. text should point to nothing */

    m.flags |= URGENT;
    printf("%d %d %d\n", m.flags, m.length, m.number);
    printf("%d\n", SPEED);
    printf("%s\n", text ? text : "no text");
    return 0;
}
