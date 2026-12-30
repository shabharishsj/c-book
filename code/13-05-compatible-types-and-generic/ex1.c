#include <stdio.h>

#define KIND(x) _Generic((x),  \
    char: "letter",            \
    int: "whole",              \
    float: "with a point",     \
    double: "with a point",    \
    default: "unknown")

int main(void)
{
    float f = 1.0f;
    char c = 'x';

    printf("%s\n", KIND(10 / 4));
    printf("%s\n", KIND(10 / 4.0));
    printf("%s\n", KIND(f));
    printf("%s\n", KIND(f * 2.0));
    printf("%s\n", KIND(c));
    printf("%s\n", KIND(c + 1));
    return 0;
}
