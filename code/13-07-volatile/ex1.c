#include <stdio.h>

enum { RECEIVED = 1, ERROR = 2 };

static unsigned int hardware = RECEIVED | ERROR;

/* Plays a status register: reading resets it to 0. */
static unsigned int read_status(void)
{
    unsigned int value = hardware;

    hardware = 0;
    return value;
}

int main(void)
{
    unsigned int status = read_status();

    if ((status & RECEIVED) != 0) {
        printf("received\n");
    }
    if ((status & ERROR) != 0) {
        printf("error\n");
    }
    printf("done\n");
    return 0;
}
