#include <stdio.h>

static const int numbers[] = {
#include "list.inc"
#include "list.inc"
    10
};

int main(void)
{
    int sum = 0;
    int count = (int)(sizeof numbers / sizeof numbers[0]);

    for (int i = 0; i < count; i++) {
        sum += numbers[i];
    }
    printf("%d %d\n", count, sum);
    return 0;
}
