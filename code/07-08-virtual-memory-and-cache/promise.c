#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* How many MB of real memory does this process occupy? (Linux only) */
static long resident_mb(void)
{
    char line[200] = "";
    long total = 0;
    long resident = 0;
    FILE *f = fopen("/proc/self/statm", "r");

    if (f == NULL) {
        return -1;
    }
    if (fgets(line, sizeof line, f) == NULL
        || sscanf(line, "%ld %ld", &total, &resident) != 2) {
        resident = -256;
    }
    fclose(f);
    return resident * 4 / 1024;    /* pages of 4 KB */
}

int main(void)
{
    size_t size = 100UL * 1024 * 1024;

    printf("at the start:  %3ld MB\n", resident_mb());

    char *p = malloc(size);

    if (p == NULL) {
        return 1;
    }
    printf("after malloc:  %3ld MB\n", resident_mb());
    memset(p, 1, size);
    printf("after writing: %3ld MB\n", resident_mb());
    printf("%d\n", p[size - 1]);
    free(p);
    return 0;
}
