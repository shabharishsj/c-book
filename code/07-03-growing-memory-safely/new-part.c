#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *counters = calloc(2, sizeof *counters);

    if (counters == NULL) {
        return 1;
    }

    int *larger = realloc(counters, 4 * sizeof *larger);

    if (larger == NULL) {
        free(counters);
        return 1;
    }
    larger[3]++;
    printf("%s\n", larger[3] == 1 ? "one" : "not one");
    free(larger);
    return 0;
}
