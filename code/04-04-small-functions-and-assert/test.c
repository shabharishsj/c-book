#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

bool is_leap(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

void test_is_leap(void)
{
    assert(is_leap(2024));
    assert(!is_leap(2023));
    assert(!is_leap(1900));
    assert(is_leap(2000));
}

int main(void)
{
    test_is_leap();
    printf("All tests passed.\n");
    return 0;
}
