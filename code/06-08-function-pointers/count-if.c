#include <stdbool.h>
#include <stdio.h>

typedef bool (*Test)(int);

int count_if(const int list[], size_t count, Test test)
{
    int found = 0;

    for (size_t i = 0; i < count; i++) {
        if (test(list[i])) {
            found++;
        }
    }
    return found;
}

bool is_even(int n)
{
    return n % 2 == 0;
}

bool is_frost(int celsius)
{
    return celsius < 0;
}

int main(void)
{
    const int degrees[] = {3, -2, 0, -7, 8, 5};

    printf("even: %d\n", count_if(degrees, 6, is_even));
    printf("frost: %d\n", count_if(degrees, 6, is_frost));
    return 0;
}
