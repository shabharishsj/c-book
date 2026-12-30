#include <errno.h>
#include <stdbool.h>
#include <string.h>
#include "slow.h"

static bool write_all(int fd, const char *data, size_t size)
{
    size_t done = 0;

    while (done < size) {
        ssize_t written = slow_write(fd, data + done, size - done);

        if (written >= 0) {
            done += (size_t)written;
        } else if (errno != EINTR) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    const char *text = "Every byte arrives.\n";

    return write_all(STDOUT_FILENO, text, strlen(text)) ? 0 : 1;
}
