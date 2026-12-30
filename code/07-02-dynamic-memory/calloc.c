#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *counters = calloc(5, sizeof *counters);

    if (counters == NULL) {
        return 1;
    }
    counters[2]++;
    for (int i = 0; i < 5; i++) {
        printf("%d ", counters[i]);
    }
    printf("\n");
    free(counters);
    return 0;
}
