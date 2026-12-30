#include <stdio.h>

int count_above(const int *list, size_t count, int limit)
{
    int found = 0;

    for (size_t i = 0; i < count; i++) {
        if (list[i] > limit) {
            found++;
        }
    }
    return found;
}

void cut_to(int *list, size_t count, int limit)
{
    for (size_t i = 0; i < count; i++) {
        if (list[i] > limit) {
            list[i] = limit;
        }
    }
}

int main(void)
{
    const int fixed[3] = {5, 50, 500};
    int changing[3] = {5, 50, 500};

    printf("%d\n", count_above(fixed, 3, 10));
    printf("%d\n", count_above(changing, 3, 10));
    cut_to(changing, 3, 100);
    printf("%d\n", changing[2]);
    return 0;
}
