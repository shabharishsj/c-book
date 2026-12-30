#ifndef SLOW_H
#define SLOW_H

#include <errno.h>
#include <unistd.h>

enum { SLOW_MOST = 3 };

static inline int slow_is_interrupted(void)
{
    static int calls;

    calls++;
    if (calls % 3 == 0) {
        errno = EINTR;
        return 1;
    }
    return 0;
}

static inline ssize_t slow_read(int fd, void *buffer, size_t size)
{
    if (slow_is_interrupted()) {
        return -1;
    }
    return read(fd, buffer, size < SLOW_MOST ? size : SLOW_MOST);
}

static inline ssize_t slow_write(int fd, const void *data, size_t size)
{
    if (slow_is_interrupted()) {
        return -1;
    }
    return write(fd, data, size < SLOW_MOST ? size : SLOW_MOST);
}

#endif
