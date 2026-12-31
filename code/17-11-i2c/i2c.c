#include "i2c.h"
#include "wires.h"

enum { PATIENCE = 1000, WRITE = 0, READ = 1 };

/* Lets go of SCL, and waits until it is really high. A slave may hold it. */
static bool raise_clock(void)
{
    scl(true);
    for (int i = 0; i < PATIENCE; i++) {
        if (scl_is_high()) {
            wires_wait();
            return true;
        }
        wires_wait();
    }
    return false;
}

static bool start(void)
{
    sda(true);
    wires_wait();
    if (!raise_clock() || !sda_is_high()) {
        return false;                           /* blocked */
    }
    sda(false);                                 /* falls while SCL is high */
    wires_wait();
    scl(false);
    wires_wait();
    return true;
}

static bool stop(void)
{
    bool ok = false;

    scl(false);                                 /* only now may SDA change */
    wires_wait();
    sda(false);
    wires_wait();
    ok = raise_clock();
    sda(true);                                  /* rises while SCL is high */
    wires_wait();
    return ok;
}

/* One beat. Writes a bit (1 also means: only listen), and returns what was
   on the wire. ok becomes false if SCL is blocked. */
static bool beat(bool bit, bool *ok)
{
    bool seen = false;

    sda(bit);
    wires_wait();
    if (!raise_clock()) {
        *ok = false;
    }
    seen = sda_is_high();
    scl(false);
    wires_wait();
    return seen;
}

/* true if somebody has acknowledged the byte. */
static bool send_byte(uint8_t byte)
{
    bool ok = true;

    for (int i = 7; i >= 0; i--) {
        beat((byte >> i & 1) != 0, &ok);
    }
    return !beat(true, &ok) && ok;              /* low means ACK */
}

static bool receive_byte(uint8_t *byte, bool more)
{
    bool ok = true;
    unsigned int value = 0;

    for (int i = 0; i < 8; i++) {
        value = value << 1 | beat(true, &ok);
    }
    beat(!more, &ok);                           /* ACK if we want another one */
    *byte = (uint8_t)value;
    return ok;
}

static bool send_all(uint8_t address, const uint8_t *data, size_t size)
{
    if (!start() || !send_byte((uint8_t)(address << 1 | WRITE))) {
        return false;
    }
    for (size_t i = 0; i < size; i++) {
        if (!send_byte(data[i])) {
            return false;
        }
    }
    return true;
}

static bool receive_all(uint8_t address, uint8_t *data, size_t size)
{
    if (!start() || !send_byte((uint8_t)(address << 1 | READ))) {
        return false;
    }
    for (size_t i = 0; i < size; i++) {
        if (!receive_byte(&data[i], i + 1 < size)) {
            return false;
        }
    }
    return true;
}

bool i2c_write(uint8_t address, const uint8_t *data, size_t size)
{
    bool ok = send_all(address, data, size);

    return stop() && ok;                        /* always stop, also after an error */
}

bool i2c_read(uint8_t address, uint8_t *data, size_t size)
{
    bool ok = receive_all(address, data, size);

    return stop() && ok;
}

bool i2c_write_read(uint8_t address, const uint8_t *out, size_t out_size, uint8_t *in,
                    size_t in_size)
{
    bool ok = send_all(address, out, out_size) && receive_all(address, in, in_size);

    return stop() && ok;
}

bool i2c_recover(void)
{
    sda(true);                                  /* let go: also means "no ACK" */
    for (int i = 0; i < 9; i++) {
        scl(false);
        wires_wait();
        raise_clock();
    }
    return stop() && sda_is_high();
}
