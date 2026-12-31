#include <stdbool.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[200];
    char slowest[31] = "";
    int slowest_ms = -1;
    int tests = 0;
    int failed = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char result[10];
        char name[31];
        int ms = 0;

        if (sscanf(line, "%9s %30s %9d", result, name, &ms) != 3) {
            continue;
        }

        bool is_failed = strcmp(result, "FAILED") == 0;

        if (!is_failed && strcmp(result, "ok") != 0) {
            continue;
        }
        tests++;
        if (is_failed) {
            failed++;
            printf("FAILED %s\n", name);
        }
        if (ms > slowest_ms) {
            slowest_ms = ms;
            memcpy(slowest, name, sizeof slowest);
        }
    }
    if (tests == 0) {
        printf("no tests found\n");
        return 1;
    }
    printf("slowest: %s (%d ms)\n", slowest, slowest_ms);
    printf("%d tests, %d failed\n", tests, failed);
    return failed == 0 ? 0 : 1;
}
