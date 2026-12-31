#ifndef BUS_H
#define BUS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* A bus to which several chips are connected, such as I2C. First sends
   out_size bytes to the address, then reads in_size bytes. Either may be 0.
   false: nobody has answered. */
struct bus {
    bool (*exchange)(void *context, uint8_t address, const uint8_t *out, size_t out_size,
                     uint8_t *in, size_t in_size);
    void *context;                      /* belongs to whoever has built the bus */
};

#endif
