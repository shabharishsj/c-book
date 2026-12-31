#ifndef FAKE_H
#define FAKE_H

#include <stdbool.h>
#include "gpio.h"

enum outside { OPEN, LOW, HIGH };       /* what is connected to the pin */

extern struct gpio fake_port;
extern volatile uint32_t fake_clock;    /* bit 0: the port is on */

void fake_reset(void);                  /* as after switching on */
void fake_connect(unsigned int pin, enum outside what);

/* What one would measure at the pin: 'H', 'L', or '?' if nobody decides. */
char fake_level(unsigned int pin);

/* Has the pin been an output with this level at any time? */
bool fake_was(unsigned int pin, char level);

#endif
