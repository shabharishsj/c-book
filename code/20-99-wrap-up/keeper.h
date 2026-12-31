#ifndef KEEPER_H
#define KEEPER_H

#include <stdbool.h>
#include "device.h"

/* Keeps the settings in the memory of the board, with wear levelling. */

/* false: there are none yet, or they make no sense. *s stays as it is. */
bool keeper_load(struct settings *s);

/* true: exactly these settings are now in the memory. (If they were there already,
   nothing is written.) false: the memory does not answer. The old settings are
   still there, and one can try again. */
bool keeper_save(const struct settings *s);

#endif
