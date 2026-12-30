#include <stdio.h>

typedef void (*Action)(int value, void *context);

void for_each(const int list[], size_t count, Action action, void *context)
{
    for (size_t i = 0; i < count; i++) {
        action(list[i], context);
    }
}

void add_to_sum(int value, void *context)
{
    int *sum = context;

    *sum += value;
}

int main(void)
{
    const int list[] = {10, 20, 30};
    int sum = 0;

    for_each(list, sizeof list / sizeof list[0], add_to_sum, &sum);
    printf("sum: %d\n", sum);
    return 0;
}
