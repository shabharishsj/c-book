#ifndef HAZARD_H
#define HAZARD_H

#include <stdint.h>

enum reg {
    OUT,                /* read and write */
    SET,                /* only write: ones set bits in OUT */
    CLEAR,              /* only write: ones delete bits in OUT */
    FLAGS,              /* write 1 to clear */
    DATA                /* reading takes out the oldest byte */
};

/* Flags */
enum { RECEIVED = 1u << 0, SENT = 1u << 1, ERROR = 1u << 2 };

void reg_write(enum reg r, uint32_t value);
uint32_t reg_read(enum reg r);

/* ---- what the outside world does ---- */

void device_sets_flags(uint32_t flags);
void device_sends_byte(uint8_t byte);           /* also sets RECEIVED */

/* f is called once, directly after the next reg_read. This is the worst
   moment: in the gap. While interrupts are locked, it has to wait. */
void interrupt_in_the_gap(void (*f)(void));
void interrupts_off(void);
void interrupts_on(void);

#endif
