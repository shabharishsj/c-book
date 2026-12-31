/* BROKEN - do not copy */
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    char command[100];

    if (argc != 3) {
        return 1;
    }
    int lines = atoi(argv[1]);

    snprintf(command, sizeof command, "head -n %d %s", lines, argv[2]);
    return system(command);
}
