#include <stdbool.h>
#include <stdio.h>

typedef bool (*Before)(int a, int b);

bool smaller(int a, int b)
{
    return a < b;
}

bool larger(int a, int b)
{
    return a > b;
}

bool by_last_digit(int a, int b)
{
    return a % 10 < b % 10;
}

void sort(int list[], size_t count, Before before)
{
    for (size_t i = 0; i < count; i++) {
        size_t first = i;

        for (size_t k = i + 1; k < count; k++) {
            if (before(list[k], list[first])) {
                first = k;
            }
        }

        int kept = list[i];

        list[i] = list[first];
        list[first] = kept;
    }
}

void print_list(const int list[], size_t count)
{
    for (size_t i = 0; i < count; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
}

int main(void)
{
    int list[] = {31, 4, 15, 92, 65, 38};
    const Before rules[] = {smaller, larger, by_last_digit};

    for (size_t r = 0; r < 3; r++) {
        sort(list, 6, rules[r]);
        print_list(list, 6);
    }
    return 0;
}
