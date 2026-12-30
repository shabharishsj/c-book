#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

struct wild {
    bool active;
    const char *name;
    uint8_t level;
    uint32_t id;
    bool locked;
    uint64_t created;
    uint16_t port;
};

struct tidy {
    const char *name;
    uint64_t created;
    uint32_t id;
    uint16_t port;
    uint8_t level;
    bool active;
    bool locked;
};

int main(void)
{
    printf("%zu %zu\n", sizeof(struct wild), sizeof(struct tidy));
    return 0;
}
