#include <errno.h>
#include <stdbool.h>
#include <string.h>
#include "slow.h"

static bool write_all(int fd, const char *data, size_t size)
{
    /* TODO: repeat until everything is written */
    return slow_write(fd, data, size) >= 0;
}

int main(void)
{
    const char *text = "Every byte arrives.\n";

    return write_all(STDOUT_FILENO, text, strlen(text)) ? 0 : 1;
}
