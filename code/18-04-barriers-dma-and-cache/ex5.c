#include <stdio.h>
#include <string.h>
#include "cache.h"

static uint8_t truth[RAM_SIZE];

int main(void)
{
    char line[100];
    int number = 0;
    int wrong = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char who[12] = "";
        char what[8] = "";
        char rest[2] = "";
        unsigned int a = 0;
        unsigned int n = 0;
        int dma = 0;

        number++;
        if (sscanf(line, "%11s %u %u %1s", who, &a, &n, rest) == 3 && n >= 1 && a < RAM_SIZE
            && n <= RAM_SIZE - a
            && (strcmp(who, "clean") == 0 || strcmp(who, "invalidate") == 0)) {
            (who[0] == 'c' ? cache_clean : cache_invalidate)(a, n);
            continue;
        }

        int parts = sscanf(line, "%11s %7s %u %u %1s", who, what, &a, &n, rest);

        dma = strcmp(who, "dma") == 0;
        if ((!dma && strcmp(who, "core") != 0) || a >= RAM_SIZE) {
            parts = 0;
        }
        if (parts == 4 && strcmp(what, "write") == 0 && n <= 255) {
            (dma ? dma_write : core_write)(a, (uint8_t)n);
            truth[a] = (uint8_t)n;
        } else if (parts == 3 && strcmp(what, "read") == 0) {
            uint8_t value = (dma ? dma_read : core_read)(a);

            printf("%s reads %u at %u", who, (unsigned)value, a);
            if (value != truth[a]) {
                printf(", but it should be %u", (unsigned)truth[a]);
                wrong++;
            }
            printf("\n");
        } else {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    printf("%d wrong reads\n", wrong);
    return wrong > 0;
}
