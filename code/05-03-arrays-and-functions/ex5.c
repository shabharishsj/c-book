#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

enum { MAX = 20 };

size_t index_of_smallest(const int list[], size_t from, size_t count)
{
    size_t best = from;

    assert(from < count);
    for (size_t i = from + 1; i < count; i++) {
        if (list[i] < list[best]) {
            best = i;
        }
    }
    return best;
}

void sort(int list[], size_t count)
{
    for (size_t i = 0; i < count; i++) {
        size_t smallest = index_of_smallest(list, i, count);
        int kept = list[i];

        list[i] = list[smallest];
        list[smallest] = kept;
    }
}

bool is_sorted(const int list[], size_t count)
{
    for (size_t i = 1; i < count; i++) {
        if (list[i] < list[i - 1]) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    int numbers[MAX] = {0};
    size_t used = 0;

    printf("Numbers: ");
    while (used < MAX && scanf("%d", &numbers[used]) == 1) {
        used++;
    }

    sort(numbers, used);
    assert(is_sorted(numbers, used));

    for (size_t i = 0; i < used; i++) {
        printf("%d ", numbers[i]);
    }
    printf("\n");
    return 0;
}
