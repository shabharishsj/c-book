#include <stdint.h>

struct __attribute__((packed)) frame {
    uint8_t start;
    uint32_t time;
    uint32_t value;
};

uint32_t *time_of(struct frame *f)
{
    return &f->time;                    /* BROKEN - do not copy */
}
