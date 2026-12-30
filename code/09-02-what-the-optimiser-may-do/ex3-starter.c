#include <stdio.h>

static int average(const int *values, int count)
{
    int first = values[0];
    int total;

    if (values == NULL || count == 0) {
        return -1;
    }
    for (int i = 1; i <= count; i++) {
        total += values[i];
    }
    return (first + total) / count;
}

int main(void)
{
    const int values[] = {10, 20, 30};
    int result = average(values, 3);

    printf("average %d\n", result);
    result = average(NULL, 0);
    if (result < 0) {
        printf("no values\n");
    }
    return 0;
}
