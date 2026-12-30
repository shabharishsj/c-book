#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char *list = getenv("COLOURS");

    if (list == NULL) {
        return 1;
    }
    for (char *word = strtok(list, ","); word != NULL; word = strtok(NULL, ",")) {
        printf("%s\n", word);
    }
    printf("COLOURS is now \"%s\"\n", getenv("COLOURS"));
    return 0;
}
