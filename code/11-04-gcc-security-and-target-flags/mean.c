#include <stdio.h>

static double mean(const int *list, int count)
{
    double sum = 0.0;

    for (int i = 0; i < count; i++) {
        sum += list[i];
    }
    return count > 0 ? sum / count : 0.0;
}

int main(void)
{
    const int steps[] = {8200, 10400, 6100};

    printf("%.1f steps a day\n", mean(steps, 3));
    return 0;
}
