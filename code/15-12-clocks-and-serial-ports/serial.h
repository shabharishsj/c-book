#ifndef SERIAL_H
#define SERIAL_H

#include <stdbool.h>

/* Every byte unchanged and at once, 8N1. speed: 9600, 19200, 38400,
   57600 or 115200. false with errno set if it does not work. */
bool serial_set_raw(int fd, int speed);

/* Opens a port such as "/dev/ttyUSB0" and sets it up. -1 for an error. */
int serial_open(const char *name, int speed);

#endif
