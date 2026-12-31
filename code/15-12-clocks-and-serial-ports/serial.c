#include <errno.h>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include "serial.h"

/* The constant for a speed, B0 if we do not know it. */
static speed_t speed_constant(int speed)
{
    switch (speed) {
    case 9600:
        return B9600;
    case 19200:
        return B19200;
    case 38400:
        return B38400;
    case 57600:
        return B57600;
    case 115200:
        return B115200;
    default:
        return B0;
    }
}

bool serial_set_raw(int fd, int speed)
{
    struct termios t;
    speed_t constant = speed_constant(speed);

    if (constant == B0) {
        errno = EINVAL;
        return false;
    }
    if (tcgetattr(fd, &t) == -1) {              /* first read what is set */
        return false;
    }
    cfmakeraw(&t);                              /* no help for people */
    t.c_cflag |= CLOCAL | CREAD;                /* no telephone modem, receive */
    t.c_cflag &= ~(tcflag_t)(CSTOPB | CRTSCTS); /* 1 stop bit, no extra wires */
    t.c_cc[VMIN] = 1;                           /* read waits for 1 byte */
    t.c_cc[VTIME] = 0;                          /* and without a time limit */
    cfsetispeed(&t, constant);
    cfsetospeed(&t, constant);
    return tcsetattr(fd, TCSAFLUSH, &t) == 0;   /* and throw away old input */
}

int serial_open(const char *name, int speed)
{
    int fd = open(name, O_RDWR | O_NOCTTY | O_CLOEXEC);

    if (fd != -1 && !serial_set_raw(fd, speed)) {
        int reason = errno;

        close(fd);
        errno = reason;
        return -1;
    }
    return fd;
}
