#include <errno.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    remove("no-such-file.txt");

    /* breaks rule 1: remove("...") above has nothing to do with this */
    int written = printf("Hello\n");

    if (errno != 0) {
        printf("printf has failed? %s, but %d characters were written\n",
               strerror(errno), written);
    }
    return 0;
}
