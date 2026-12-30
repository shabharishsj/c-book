#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

typedef int middle_function(int x, int y, int z);

static int a(int x, int y, int z)
{
    (void)x;
    (void)z;
    return y;
}

static int b(int x, int y, int z)
{
    return (x + y + z) / 3;
}

static int c(int x, int y, int z)
{
    if ((x <= y && y <= z) || (z <= y && y <= x)) {
        return y;
    }
    if ((y <= x && x <= z) || (z <= x && x <= y)) {
        return x;
    }
    return z;
}

static int d(int x, int y, int z)
{
    if (x < y) {
        return y < z ? y : (x < z ? z : x);
    }
    return x < z ? x : y;
}

static int e(int x, int y, int z)
{
    if ((x < y && y < z) || (z < y && y < x)) {
        return y;
    }
    if ((y < x && x < z) || (z < x && x < y)) {
        return x;
    }
    return z;
}

static bool accepts(middle_function *middle)
{
    static const struct {
        int x;
        int y;
        int z;
        int expected;
    } cases[] = {
        /* all six orders of three different numbers */
        {1, 5, 100, 5}, {1, 100, 5, 5}, {5, 1, 100, 5},
        {5, 100, 1, 5}, {100, 1, 5, 5}, {100, 5, 1, 5},
        /* two are equal: the small ones, then the large ones */
        {2, 2, 9, 2}, {2, 9, 2, 2}, {9, 2, 2, 2},
        {2, 9, 9, 9}, {9, 2, 9, 9}, {9, 9, 2, 9},
        /* all equal, and negative numbers */
        {4, 4, 4, 4}, {-3, -1, -2, -2},
    };

    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        if (middle(cases[i].x, cases[i].y, cases[i].z) != cases[i].expected) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    static const struct {
        const char *name;
        middle_function *function;
    } versions[] = {{"a", a}, {"b", b}, {"c", c}, {"d", d}, {"e", e}};

    for (size_t i = 0; i < sizeof versions / sizeof versions[0]; i++) {
        printf("%s: %s\n", versions[i].name,
               accepts(versions[i].function) ? "accepted" : "refused");
    }
    return 0;
}
