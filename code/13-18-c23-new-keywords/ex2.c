#include <stdint.h>
#include <stdio.h>

struct message {
    uint8_t flags;
    uint8_t length;
    uint16_t number;
};

static_assert(sizeof(struct message) == 4);

#define URGENT 0b1100'0000
#define SPEED 96'000

int main(void)
{
    struct message m = {.flags = 0xFF, .length = 9, .number = 77};
    const char *text = "old";

    m = (struct message){};
    text = nullptr;

    m.flags |= URGENT;
    printf("%d %d %d\n", m.flags, m.length, m.number);
    printf("%d\n", SPEED);
    printf("%s\n", text ? text : "no text");
    return 0;
}
