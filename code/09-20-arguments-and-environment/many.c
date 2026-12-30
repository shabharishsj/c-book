#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    if (argc < 1) {                         /* very rare, but allowed */
        return 1;
    }

    const char *slash = strrchr(argv[0], '/');
    const char *name = slash != NULL ? slash + 1 : argv[0];

    if (strcmp(name, "bye") == 0) {
        printf("Goodbye.\n");
    } else {
        printf("Hello.\n");
    }
    return 0;
}
