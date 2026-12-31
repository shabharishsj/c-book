#include <stdio.h>
#include "hazard.h"

static void look(void)
{
    if (reg_read(FLAGS) & RECEIVED) {
        printf("byte %u\n", (unsigned)reg_read(DATA));
        reg_write(FLAGS, reg_read(FLAGS) | RECEIVED);
    }
    if (reg_read(FLAGS) & ERROR) {
        printf("error\n");
        reg_write(FLAGS, reg_read(FLAGS) | ERROR);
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
