#include <stdio.h>
#include <string.h>

enum { NAME = 100, LINE = 300 };

int main(void)
{
    char line[LINE];
    char largest_name[NAME] = "";
    unsigned int largest = 0;
    unsigned int flash = 0;
    unsigned int ram = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[NAME];
        char kind = 0;
        unsigned int size = 0;

        if (sscanf(line, "%*x %x %c %99s", &size, &kind, name) != 3
            || strchr("TtRrDdBb", kind) == NULL) {
            continue;
        }
        if (strchr("TtRrDd", kind) != NULL) {
            flash += size;
        }
        if (strchr("DdBb", kind) != NULL) {
            ram += size;
        }
        if (size > largest) {
            largest = size;
            strcpy(largest_name, name);
        }
    }
    printf("flash %u\nram %u\n", flash, ram);
    if (largest > 0) {
        printf("largest %s %u\n", largest_name, largest);
    }
    return 0;
}
