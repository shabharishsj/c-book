#include <assert.h>
#include <stdio.h>
#include <string.h>

size_t remove_at(int list[], size_t count, size_t where)
{
    assert(where < count);
    memmove(&list[where], &list[where + 1], (count - where - 1) * sizeof list[0]);
    return count - 1;
}

int main(void)
{
    int list[] = {10, 20, 30, 40, 50};
    const int expected[] = {20, 40};
    size_t count = 5;

    count = remove_at(list, count, 4);
    count = remove_at(list, count, 0);
    count = remove_at(list, count, 1);
    assert(count == 2);
    assert(memcmp(list, expected, sizeof expected) == 0);
    printf("All tests passed.\n");
    return 0;
}
