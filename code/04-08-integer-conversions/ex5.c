#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

bool is_less(int a, unsigned int b)
{
    return a < 0 || (unsigned int)a < b;
}

void test_is_less(void)
{
    assert(is_less(-5, 10));
    assert(!is_less(10, 5));
    assert(!is_less(5, 5));
    assert(is_less(-1, 0));
    assert(is_less(INT_MAX, UINT_MAX));
    assert(!is_less(0, 0));
    assert(is_less(INT_MIN, 0));
}

void print_row(int a, unsigned int b)
{
    printf("%9d %10u%7d%8d\n", a, b, is_less(a, b), (unsigned int)a < b);
}

int main(void)
{
    test_is_less();
    printf("%9s %10s%7s%8s\n", "a", "b", "right", "simple");
    print_row(-5, 10);
    print_row(3, 10);
    print_row(-1, UINT_MAX);
    return 0;
}
