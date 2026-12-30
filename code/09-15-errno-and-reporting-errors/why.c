#include <errno.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    if (remove("no-such-file.txt") != 0) {
        printf("error number %d: %s\n", errno, strerror(errno));
    }
    if (remove("/dev/null/x") != 0) {
        printf("error number %d: %s\n", errno, strerror(errno));
    }
    return 0;
}
