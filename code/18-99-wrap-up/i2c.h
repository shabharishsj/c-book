#ifndef I2C_H
#define I2C_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* address: 7 bits. false: nobody answered, or the bus is blocked.
   size may be 0: then only the address is sent, to see whether anybody is there. */
bool i2c_write(uint8_t address, const uint8_t *data, size_t size);
bool i2c_read(uint8_t address, uint8_t *data, size_t size);

/* First writes, then reads, without a stop in between. */
bool i2c_write_read(uint8_t address, const uint8_t *out, size_t out_size, uint8_t *in,
                    size_t in_size);

/* Frees a bus that is blocked by a slave. false: it did not work. */
bool i2c_recover(void);

#endif
