#include <stdio.h>
#include "table.h"

int main(void)
{
    struct table ages = {0};

    if (!table_set(&ages, "Ada", 36) || !table_set(&ages, "Ben", 41)
        || !table_set(&ages, "Cleo", 29) || !table_set(&ages, "Ben", 42)) {
        table_free(&ages);
        return 1;
    }

    const int *ben = table_get(&ages, "Ben");
    const int *dan = table_get(&ages, "Dan");

    printf("Ben: %d\n", ben != NULL ? *ben : -1);
    printf("Dan: %s\n", dan != NULL ? "known" : "unknown");
    bool first_time = table_remove(&ages, "Ada");
    bool second_time = table_remove(&ages, "Ada");

    printf("removed: %d %d\n", first_time, second_time);
    printf("%zu entries\n", ages.count);
    table_free(&ages);
    return 0;
}
