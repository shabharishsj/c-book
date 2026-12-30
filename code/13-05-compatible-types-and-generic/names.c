#include <stdio.h>

#define TYPE_NAME(x) _Generic((x), \
    char: "char",                  \
    int: "int",                    \
    unsigned int: "unsigned int",  \
    long: "long",                  \
    float: "float",                \
    double: "double",              \
    char *: "char *",              \
    int *: "int *",                \
    default: "something else")

int main(void)
{
    char letter = 'a';
    const int fixed = 5;
    short small = 1;
    int list[3] = {0};

    printf("%s\n", TYPE_NAME(letter));
    printf("%s\n", TYPE_NAME(fixed));
    printf("%s\n", TYPE_NAME(small));
    printf("%s\n", TYPE_NAME(small + small));
    printf("%s\n", TYPE_NAME(list));
    printf("%s\n", TYPE_NAME("text"));
    printf("%s\n", TYPE_NAME('a'));
    printf("%s\n", TYPE_NAME(letter == 'a'));
    return 0;
}
