#include <stdint.h>
#include <stdio.h>

enum kind : uint8_t {
    KIND_START = 1,
    KIND_DATA  = 2,
    KIND_STOP  = 3,
};

struct message {
    enum kind kind;
    uint8_t length;
    uint16_t value;
};

static_assert(sizeof(struct message) == 4);

int main(void)
{
    struct message m = {.kind = KIND_DATA, .length = 2, .value = 500};

    printf("%zu %d\n", sizeof m.kind, m.kind);
    return 0;
}
