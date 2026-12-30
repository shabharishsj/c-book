#ifndef BITS_H
#define BITS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Writes fields of 1 to 32 bits into an array, the highest bit first.
   After the first failure, nothing more is written, and failed stays true. */
struct bit_writer {
    uint8_t *bytes;
    size_t room;                /* in bits */
    size_t used;                /* in bits */
    bool failed;
};

struct bit_writer bits_write_to(uint8_t *bytes, size_t size);
void bits_put(struct bit_writer *w, uint32_t value, int width);
void bits_put_signed(struct bit_writer *w, int32_t value, int width);
size_t bits_bytes_used(const struct bit_writer *w);

/* Reads them again. After the first failure, every field is 0. */
struct bit_reader {
    const uint8_t *bytes;
    size_t size;                /* in bits */
    size_t used;                /* in bits */
    bool failed;
};

struct bit_reader bits_read_from(const uint8_t *bytes, size_t size);
uint32_t bits_get(struct bit_reader *r, int width);
int32_t bits_get_signed(struct bit_reader *r, int width);
size_t bits_left(const struct bit_reader *r);

#endif
