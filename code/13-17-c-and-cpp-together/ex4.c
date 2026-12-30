#include <stdio.h>
#include "tally.h"

int main(void)
{
    struct tally *t = tally_new();
    int value = 0;

    if (t == NULL) {
        return 1;
    }
    while (scanf("%d", &value) == 1) {
        tally_add(t, value);
    }
    printf("%d values, largest %d\n", tally_count(t), tally_largest(t));
    tally_free(t);
    return 0;
}
