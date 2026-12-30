#include <stdint.h>

struct message {
    uint8_t kind;
    uint32_t value;
};

static_assert(sizeof(struct message) == 5);

int main(void)
{
    return 0;
}
