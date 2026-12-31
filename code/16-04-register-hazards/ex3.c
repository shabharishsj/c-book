#include <stdio.h>
#include "hazard.h"

static void look(void)
{
    uint32_t flags = reg_read(FLAGS);           /* look only once */

    reg_write(FLAGS, flags);                    /* delete what we have seen */
    if (flags & RECEIVED) {
        printf("byte %u\n", (unsigned)reg_read(DATA));
    }
    if (flags & ERROR) {
        printf("error\n");
    }
}

int main(void)
{
    device_sends_byte(65);
    device_sets_flags(ERROR);
    look();
    printf("flags left: %u\n", (unsigned)reg_read(FLAGS));
    return 0;
}
