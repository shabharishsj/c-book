#include <stdio.h>
#include <stdlib.h>

enum { NUMBERS = 240, LEVELS = 256 };

int main(int argc, char *argv[])
{
    int priority[NUMBERS];
    char line[100];
    char *end = NULL;
    long bits = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    int lines = 0;
    int levels = 0;
    int printed = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || bits < 1 || bits > 8) {
        fprintf(stderr, "Usage: ex4 BITS\n");
        return 2;
    }
    for (int i = 0; i < NUMBERS; i++) {
        priority[i] = -1;                       /* not waiting */
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        int number = 0;
        int p = 0;
        char rest[2] = "";

        lines++;
        if (sscanf(line, "%d %d %1s", &number, &p, rest) != 2 || number < 0 || number >= NUMBERS
            || p < 0 || p >= LEVELS || priority[number] != -1) {
            fprintf(stderr, "line %d: wrong\n", lines);
            return 2;
        }
        priority[number] = p & (0xFF00 >> bits);
    }
    if (lines == 0) {
        printf("nothing\n");
        return 0;
    }
    for (int p = 0; p < LEVELS; p++) {
        int before = printed;

        for (int i = 0; i < NUMBERS; i++) {
            if (priority[i] == p) {
                printf("%s%d", printed > 0 ? " " : "", i);
                printed++;
            }
        }
        levels += printed > before;
    }
    printf("\n%d levels\n", levels);
    return 0;
}
