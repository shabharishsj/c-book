#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <wchar.h>

#define NAME_OF(x) _Generic((x),                    \
        int: "int",                                 \
        unsigned int: "unsigned int",               \
        long: "long",                               \
        unsigned long: "unsigned long",             \
        long long: "long long",                     \
        unsigned long long: "unsigned long long",   \
        default: "something else")

#define SHOW(type) \
    printf("%-10s is %-14s %zu bytes\n", #type, NAME_OF((type)0), sizeof(type))

int main(void)
{
    SHOW(size_t);
    SHOW(ptrdiff_t);
    SHOW(int32_t);
    SHOW(int64_t);
    SHOW(time_t);
    SHOW(wchar_t);
    return 0;
}
