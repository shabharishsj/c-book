#ifndef OUTSIDE_H
#define OUTSIDE_H

#include <stdbool.h>
#include <stdint.h>

/* Everything that the refrigerator device needs from outside. */
bool outside_read(int *tenths);             /* tenths of a degree. false: no answer */
void outside_siren(bool on);
bool outside_message(const char *text);     /* false: no network */
uint32_t outside_now_s(void);               /* seconds since the start */

#endif
