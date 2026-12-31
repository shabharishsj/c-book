#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct normal {
    uint8_t start;
    uint32_t time;
    uint16_t sum;
};

struct __attribute__((packed)) tight {
    uint8_t start;
    uint32_t time;
    uint16_t sum;
};

struct __attribute__((aligned(16))) wide {
    uint8_t start;
    uint32_t time;
    uint16_t sum;
};

int main(void)
{
    printf("normal: time at %zu, size %zu\n", offsetof(struct normal, time),
           sizeof(struct normal));
    printf("tight: time at %zu, size %zu\n", offsetof(struct tight, time),
           sizeof(struct tight));
    printf("wide: time at %zu, size %zu\n", offsetof(struct wide, time),
           sizeof(struct wide));
    return 0;
}
