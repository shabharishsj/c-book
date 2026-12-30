#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct packet {
    uint32_t id;
    uint8_t kind;
    uint8_t data[];
};

int main(void)
{
    printf("sizeof %zu, data at %zu\n",
           sizeof(struct packet), offsetof(struct packet, data));
    return 0;
}
