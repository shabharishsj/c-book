#include <assert.h>
#include <stdio.h>

int sum(const int *list, size_t count)
{
    int total = 0;

    for (size_t i = 0; i < count; i++) {
        total += list[i];
    }
    return total;
}

void add_to_all(int *list, size_t count, int amount)
{
    for (size_t i = 0; i < count; i++) {
        list[i] += amount;
    }
}

void copy_list(int *to, const int *from, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        to[i] = from[i];
    }
}

const char *unit(void)
{
    return "litres";
}

int main(void)
{
    const int fixed[3] = {1, 2, 3};
    int work[3] = {0};

    copy_list(work, fixed, 3);
    add_to_all(work, 3, 10);
    assert(sum(fixed, 3) == 6);
    assert(sum(work, 3) == 36);
    printf("%d %s\n", sum(work, 3), unit());
    return 0;
}
