#include <errno.h>
#include <stdio.h>
#include <string.h>

static void log_attempt(const char *name)
{
    /* an innocent helper function */
    remove("/dev/null/x");
    printf("tried: %s\n", name);
}

int main(void)
{
    if (remove("no-such-file.txt") != 0) {
        log_attempt("no-such-file.txt");
        printf("reason: %s\n", strerror(errno));
    }
    return 0;
}
