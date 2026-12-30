#include <stdio.h>
#include "ex3-counter.h"

int main(void)
{
    struct counter c = {.limit = 3};

    for (int i = 0; i < 3; i++) {
        counter_add(&c);
    }
    printf("%d\n", counter_value(&c));
    if (!counter_add(&c)) {
        printf("limit reached\n");
    }
    return 0;
}
