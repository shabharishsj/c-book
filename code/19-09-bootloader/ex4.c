#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool parse(const char *text, long most, long *value)
{
    char *end = NULL;

    *value = strtol(text, &end, 10);
    return end != text && *end == '\0' && *value >= 1 && *value <= most;
}

int main(int argc, char *argv[])
{
    char line[100];
    long flash = 0;
    long sector = 0;
    long used = 0;                              /* sectors */

    if (argc != 3 || !parse(argv[1], 1024, &flash) || !parse(argv[2], flash, &sector)
        || flash % sector != 0) {
        fprintf(stderr, "Usage: ex4 FLASH SECTOR\n");
        return 2;
    }

    long all = flash / sector;

    sector *= 1024;                             /* from here on in bytes */
    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        char name[17] = "";
        char rest[2] = "";
        long bytes = 0;

        if (sscanf(line, "%16s %ld %1s", name, &bytes, rest) != 2 || strlen(name) > 15 || bytes < 1
            || bytes > 10000000) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        long count = (bytes + sector - 1) / sector;

        if (count > all - used) {
            printf("%s does not fit\n", name);
            return 1;
        }
        printf("0x%05lx %s: %ld sectors, %ld bytes unused\n", (unsigned long)(used * sector), name,
               count, count * sector - bytes);
        used += count;
    }
    printf("free: %ld sectors\n", all - used);
    return 0;
}
