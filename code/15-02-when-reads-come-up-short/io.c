#include <errno.h>
#include <unistd.h>
#include "io.h"

ssize_t read_all(int fd, void *buffer, size_t size)
{
    char *next = buffer;
    size_t done = 0;

    while (done < size) {
        ssize_t got = read(fd, next + done, size - done);

        if (got == 0) {
            break;                      /* the end */
        }
        if (got == -1) {
            if (errno == EINTR) {
                continue;               /* only called away: ask again */
            }
            return -1;
        }
        done += (size_t)got;
    }
    return (ssize_t)done;
}

bool write_all(int fd, const void *data, size_t size)
{
    const char *next = data;
    size_t done = 0;

    while (done < size) {
        ssize_t written = write(fd, next + done, size - done);

        if (written == -1) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        done += (size_t)written;
    }
    return true;
}
