#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *name = getenv("GREET_NAME");

    if (name == NULL) {
        printf("GREET_NAME is not set.\n");
    } else if (name[0] == '\0') {
        printf("GREET_NAME is set, but empty.\n");
    } else {
        printf("Hello, %s!\n", name);
    }
    return 0;
}
