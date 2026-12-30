#include <stdio.h>
#include <stdlib.h>

static const char *temporary = NULL;

static void remove_temporary(void)
{
    if (temporary != NULL && remove(temporary) == 0) {
        printf("%s removed\n", temporary);
    }
}

static void give_up(const char *reason)
{
    fprintf(stderr, "error: %s\n", reason);
    exit(EXIT_FAILURE);
}

int main(void)
{
    if (atexit(remove_temporary) != 0) {
        return EXIT_FAILURE;
    }

    FILE *file = fopen("work.tmp", "wx");       /* x: only if it is new */

    if (file == NULL) {
        give_up("no temporary file");
    }
    temporary = "work.tmp";
    fclose(file);
    give_up("something went wrong in the middle");
}
