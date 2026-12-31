#include <stdio.h>

#include "count.h"

int main(void)
{
    int failed = 0;

    failed += count_char("banana", 'a') != 3;
    failed += count_char("", 'a') != 0;
    failed += count_char("xyz", 'a') != 0;
    printf("%d failed\n", failed);
    return failed == 0 ? 0 : 1;
}
