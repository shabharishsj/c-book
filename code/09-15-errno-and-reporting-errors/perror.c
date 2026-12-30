#include <errno.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    const char *name = argc > 1 ? argv[1] : "old-letters.txt";

    if (remove(name) != 0) {
        int error = errno;

        perror(name);
        fprintf(stderr, "cannot delete \"%s\": %s\n", name, strerror(error));
        return 1;
    }
    return 0;
}
