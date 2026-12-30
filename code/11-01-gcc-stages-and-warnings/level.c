#include <stdlib.h>

int start_level(int argc, char *argv[])
{
    int level;

    if (argc == 2) {
        level = atoi(argv[1]);
    }
    return level;
}
