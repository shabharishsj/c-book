#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    char command[200] = "";

    if (argc != 2) {
        return 2;
    }
    snprintf(command, sizeof command, "wc -l < %s", argv[1]);    /* BROKEN */
    return system(command) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
