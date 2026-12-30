#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[300] = "";
    char largest[100] = "";
    unsigned long most = 0;
    unsigned long total = 0;
    int count = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        unsigned long size = 0;
        char name[100] = "";

        if (sscanf(line, "%*s %lx %*s %99s", &size, name) != 2) {
            continue;
        }
        count++;
        total += size;
        if (size > most) {
            most = size;
            strcpy(largest, name);
        }
    }
    printf("%d symbols, %lu bytes\n", count, total);
    printf("largest: %s with %lu bytes\n", largest, most);
    return 0;
}
