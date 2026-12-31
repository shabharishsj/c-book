#include <stdint.h>

struct __attribute__((packed)) frame {
    uint8_t start;
    uint32_t time;
    uint32_t value;
};

uint32_t read_u32(const uint8_t *bytes)
{
    return bytes[0] | (uint32_t)bytes[1] << 8 | (uint32_t)bytes[2] << 16
           | (uint32_t)bytes[3] << 24;
}

uint32_t get_time(const struct frame *f)
{
    return f->time;
}
