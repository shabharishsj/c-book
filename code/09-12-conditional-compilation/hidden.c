#include <stdio.h>
#include <string.h>

int main(void)
{
    char *copy = strdup("Hello");

    if (copy != NULL) {
        printf("%s\n", copy);
    }
    return 0;
}
