#include "say.h"

/* Nobody calls these two. */
void never_called(void)
{
    say("this text is never printed, but it needs room in the flash\n");
}

const uint32_t unused_table[200] = {1, 2, 3};
