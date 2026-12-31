#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { LINE = 32 };

int main(void)
{
    char line[100];
    int number = 0;
    bool all_safe = true;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[16] = "";
        char hex[11] = "";
        char rest[2] = "";
        unsigned int address = 0;
        unsigned int size = 0;

        number++;
        if (sscanf(line, "%15s %10s %u %1s", name, hex, &size, rest) != 3
            || strncmp(hex, "0x", 2) != 0 || sscanf(hex + 2, "%x%1s", &address, rest) != 1
            || address < 0x20000000 || address > 0x2FFFFFFF || size < 1 || size > 1000000) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        unsigned int front = address % LINE;
        unsigned int behind = (LINE - (address + size) % LINE) % LINE;
        unsigned int lines = (front + size + behind) / LINE;

        printf("%s: ", name);
        if (front == 0 && behind == 0) {
            printf("safe, %u line%s\n", lines, lines == 1 ? "" : "s");
        } else {
            printf("%u line%s, %u foreign bytes in front, %u behind\n", lines,
                   lines == 1 ? "" : "s", front, behind);
            all_safe = false;
        }
    }
    return all_safe ? 0 : 1;
}
