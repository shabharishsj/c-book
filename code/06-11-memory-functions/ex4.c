#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { MAX = 10 };

/* list must have room for count + 1 elements. */
size_t insert_sorted(int list[], size_t count, int value)
{
    size_t where = 0;

    while (where < count && list[where] <= value) {
        where++;
    }
    memmove(&list[where + 1], &list[where], (count - where) * sizeof list[0]);
    list[where] = value;
    return count + 1;
}

static void test_insert(void)
{
    int list[5] = {0};
    const int expected[] = {1, 3, 3, 7};
    size_t count = 0;

    count = insert_sorted(list, count, 3);
    count = insert_sorted(list, count, 7);
    count = insert_sorted(list, count, 1);
    count = insert_sorted(list, count, 3);
    assert(count == 4);
    assert(memcmp(list, expected, sizeof expected) == 0);
}

int main(void)
{
    int list[MAX] = {0};
    size_t count = 0;
    int value = 0;

    test_insert();

    printf("Numbers: ");
    while (count < MAX && scanf("%d", &value) == 1) {
        count = insert_sorted(list, count, value);
    }
    for (size_t i = 0; i < count; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
    return 0;
}
