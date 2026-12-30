#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

struct date {
    int year;
    int month;
    int day;
};

static int compare_ints(int x, int y)
{
    return (x > y) - (x < y);
}

static int compare_dates(const void *a, const void *b)
{
    const struct date *x = a;
    const struct date *y = b;

    if (x->year != y->year) {
        return compare_ints(x->year, y->year);
    }
    if (x->month != y->month) {
        return compare_ints(x->month, y->month);
    }
    return compare_ints(x->day, y->day);
}

int main(void)
{
    struct date list[] = {
        {2027, 3, 1}, {2026, 12, 31}, {2027, 1, 15}, {2027, 1, 2}
    };

    assert(compare_dates(&list[0], &list[0]) == 0);
    assert(compare_dates(&list[1], &list[0]) < 0);
    assert(compare_dates(&list[2], &list[3]) > 0);
    qsort(list, 4, sizeof list[0], compare_dates);
    for (int i = 0; i < 4; i++) {
        printf("%d-%02d-%02d\n", list[i].year, list[i].month, list[i].day);
    }
    return 0;
}
