#include <stddef.h>
#include <stdio.h>

#define KIND(x) _Generic((x),       \
    unsigned long: "unsigned long", \
    size_t: "size_t",               \
    default: "other")

int main(void)
{
    printf("%s\n", KIND(sizeof(int)));
    return 0;
}
