#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    if (strcmp(getenv("SPEED_MODE"), "fast") == 0) {
        printf("fast\n");
    } else {
        printf("normal\n");
    }
    return 0;
}
