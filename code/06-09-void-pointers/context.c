#include <stdbool.h>
#include <stdio.h>

typedef bool (*Test)(int value, void *context);

int count_if(const int list[], size_t count, Test test, void *context)
{
    int found = 0;

    for (size_t i = 0; i < count; i++) {
        if (test(list[i], context)) {
            found++;
        }
    }
    return found;
}

bool is_above(int value, void *context)
{
    const int *limit = context;

    return value > *limit;
}

int main(void)
{
    const int list[] = {5, 12, 8, 31, 10};
    int limit = 0;

    printf("Limit: ");
    if (scanf("%d", &limit) != 1) {
        return 1;
    }
    printf("%d above\n", count_if(list, 5, is_above, &limit));
    return 0;
}
