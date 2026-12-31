/* BROKEN - do not copy */
#include <stdio.h>

#include "status.h"

MUST_USE static enum status valve_close(void)
{
    return STATUS_HARDWARE;
}

int main(void)
{
    valve_close();
    printf("watering finished\n");
    return 0;
}
