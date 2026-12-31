/* BROKEN - do not copy */
#include <stdio.h>

/* Returns the average temperature, or -1 if there are no values. */
static int average(const int *values, int count)
{
    if (count == 0) {
        return 0;
    }

    int sum = 0;

    for (int i = 0; i < count; i++) {
        sum += values[i];
    }
    return sum / count;
}

int main(void)
{
    int nothing[1] = {0};
    int result = average(nothing, 0);

    if (result == -1) {
        printf("no values yet\n");
    } else {
        printf("average %d degrees, heating on\n", result);
    }
    return 0;
}
