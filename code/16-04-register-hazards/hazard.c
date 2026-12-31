#include <stdbool.h>
#include <stddef.h>
#include "hazard.h"

enum { BYTES = 16 };

static uint32_t out;
static uint32_t flags;
static uint8_t bytes[BYTES];
static unsigned int bytes_in;
static unsigned int bytes_out;
static void (*waiting)(void);
static bool locked;
static bool pending;

static void run_interrupt(void)
{
    void (*f)(void) = waiting;

    waiting = NULL;
    pending = false;
    if (f != NULL) {
        f();
    }
}

void reg_write(enum reg r, uint32_t value)
{
    switch (r) {
    case OUT:
        out = value;
        break;
    case SET:
        out |= value;
        break;
    case CLEAR:
        out &= ~value;
        break;
    case FLAGS:
        flags &= ~value;
        break;
    case DATA:
        break;
    }
}

uint32_t reg_read(enum reg r)
{
    uint32_t value = 0;

    if (r == OUT) {
        value = out;
    } else if (r == FLAGS) {
        value = flags;
    } else if (r == DATA && bytes_in != bytes_out) {
        value = bytes[bytes_out % BYTES];
        bytes_out++;
    }
    if (waiting != NULL) {
        if (locked) {
            pending = true;
        } else {
            run_interrupt();
        }
    }
    return value;
}

void device_sets_flags(uint32_t new_flags)
{
    flags |= new_flags;
}

void device_sends_byte(uint8_t byte)
{
    if (bytes_in - bytes_out < BYTES) {
        bytes[bytes_in % BYTES] = byte;
        bytes_in++;
    }
    flags |= RECEIVED;
}

void interrupt_in_the_gap(void (*f)(void))
{
    waiting = f;
}

void interrupts_off(void)
{
    locked = true;
}

void interrupts_on(void)
{
    locked = false;
    if (pending) {
        run_interrupt();
    }
}
