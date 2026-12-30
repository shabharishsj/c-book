#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char *mode = getenv("SPEED_MODE");

    if (mode != NULL && strcmp(mode, "fast") == 0) {
        printf("fast\n");
    } else {
        printf("normal\n");
    }
    return 0;
}
