#include <stdio.h>
#include "ex5-set.h"

int main(void)
{
    struct set *seen = set_new();
    int value = 0;

    if (seen == NULL) {
        return 1;
    }
    while (scanf("%d", &value) == 1) {
        if (set_contains(seen, value)) {
            printf("%d again\n", value);
        } else if (!set_add(seen, value)) {
            set_free(seen);
            return 1;
        }
    }
    printf("%zu different ones\n", set_count(seen));
    set_free(seen);
    return 0;
}
