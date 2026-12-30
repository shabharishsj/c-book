#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char *copy = strdup("Hello");

    if (copy != NULL) {
        printf("%s\n", copy);
    }
    free(copy);
    return 0;
}
