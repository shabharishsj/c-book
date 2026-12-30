#include <stdio.h>
#include "ex4-int_list.h"

int main(void)
{
    struct int_list list = {0};
    int value = 0;

    while (scanf("%d", &value) == 1) {
        if (!int_list_add(&list, value)) {
            fprintf(stderr, "Not enough memory.\n");
            int_list_free(&list);
            return 1;
        }
    }
    printf("%zu numbers, sum %ld\n", list.count, int_list_sum(&list));
    int_list_free(&list);
    return 0;
}
