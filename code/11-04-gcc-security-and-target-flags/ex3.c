#include <stdio.h>
#include <string.h>

#define LIMIT 100

int main(void)
{
    char line[300] = "";
    int largest = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char place[200] = "";
        char kind[20] = "";
        int bytes = 0;

        if (sscanf(line, "%199s %d %19s", place, &bytes, kind) != 3) {
            continue;
        }

        const char *colon = strrchr(place, ':');
        const char *name = colon == NULL ? place : colon + 1;

        if (bytes > LIMIT) {
            printf("%s needs %d bytes\n", name, bytes);
        }
        if (strcmp(kind, "dynamic") == 0) {
            printf("%s has no fixed size\n", name);
        }
        if (bytes > largest) {
            largest = bytes;
        }
    }
    printf("largest: %d\n", largest);
    return 0;
}
