#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char *message = malloc(20);

    if (message == NULL) {
        return 1;
    }
    strcpy(message, "important");
    free(message);

    char *other = malloc(20);

    if (other != NULL) {
        strcpy(other, "nonsense");
    }
    printf("%s\n", message);
    free(other);
    return 0;
}
