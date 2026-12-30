#include "bits.h"

enum { BYTE = 8, WIDEST = 32 };

struct bit_writer bits_write_to(uint8_t *bytes, size_t size)
{
    return (struct bit_writer){.bytes = bytes, .room = size * BYTE};
}

/* The largest value with this number of bits. */
static uint32_t largest(int width)
{
    return UINT32_MAX >> (WIDEST - width);
}

void bits_put(struct bit_writer *w, uint32_t value, int width)
{
    if (w->failed || width < 1 || width > WIDEST || value > largest(width)
        || (size_t)width > w->room - w->used) {
        w->failed = true;
        return;
    }
    for (int i = width - 1; i >= 0; i--) {
        uint8_t mask = (uint8_t)(0x80U >> (w->used % BYTE));
        uint8_t *byte = &w->bytes[w->used / BYTE];

        if ((value >> i & 1U) != 0) {
            *byte = (uint8_t)(*byte | mask);
        } else {
            *byte = (uint8_t)(*byte & ~mask);
        }
        w->used++;
    }
}

void bits_put_signed(struct bit_writer *w, int32_t value, int width)
{
    if (width < 2 || width > WIDEST) {
        w->failed = true;
        return;
    }

    int32_t highest = (int32_t)largest(width - 1);

    if (value > highest || value < -highest - 1) {
        w->failed = true;
        return;
    }
    bits_put(w, (uint32_t)value & largest(width), width);
}

size_t bits_bytes_used(const struct bit_writer *w)
{
    return (w->used + BYTE - 1) / BYTE;
}

struct bit_reader bits_read_from(const uint8_t *bytes, size_t size)
{
    return (struct bit_reader){.bytes = bytes, .size = size * BYTE};
}

uint32_t bits_get(struct bit_reader *r, int width)
{
    uint32_t value = 0;

    if (r->failed || width < 1 || width > WIDEST || (size_t)width > bits_left(r)) {
        r->failed = true;
        return 0;
    }
    for (int i = 0; i < width; i++) {
        uint32_t byte = r->bytes[r->used / BYTE];

        value = value << 1 | (byte >> (BYTE - 1 - r->used % BYTE) & 1U);
        r->used++;
    }
    return value;
}

int32_t bits_get_signed(struct bit_reader *r, int width)
{
    if (width < 2) {
        r->failed = true;
        return 0;
    }

    uint32_t value = bits_get(r, width);

    if (r->failed || value <= largest(width - 1)) {
        return (int32_t)value;
    }
    /* negative: the distance to the largest value, without any overflow */
    return -(int32_t)(largest(width) - value) - 1;
}

size_t bits_left(const struct bit_reader *r)
{
    return r->size - r->used;
}
