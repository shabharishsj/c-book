#include <stdio.h>

static int average(const int *list, unsigned count)
{
    int sum = 0;

    for (int i = 0; i < count; i++) {
        sum += list[i];
    }
    return sum / count;
}

int main(void)
{
    const int night[] = {-4, -6, -2};
    int coldest = night[0];

    for (int i = 1; i < 3; i++) {
        if (night[i] < coldest) {
            coldest == night[i];
        }
    }
    printf("coldest %d, average %d\n", coldest, average(night, 3));
    return 0;
}
