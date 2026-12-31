#include <stdio.h>
#include "hazard.h"

int main(void)
{
    device_sets_flags(RECEIVED | ERROR);
    reg_write(FLAGS, reg_read(FLAGS) | RECEIVED);       /* FLAGS |= RECEIVED */
    printf("with |=  %u: the error has disappeared\n", (unsigned)reg_read(FLAGS));

    device_sets_flags(RECEIVED | ERROR);
    reg_write(FLAGS, RECEIVED);                         /* FLAGS = RECEIVED */
    printf("with =   %u: the error is still there\n", (unsigned)reg_read(FLAGS));
    return 0;
}
