#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static_assert(sizeof(long long) * CHAR_BIT >= 64, "long long is too small");

static void print_type(const char *name, size_t bytes, long long largest)
{
    printf("%-8s %3zu bits, up to %lld\n", name, bytes * CHAR_BIT, largest);
}

int main(void)
{
    print_type("char", sizeof(char), CHAR_MAX);
    print_type("short", sizeof(short), SHRT_MAX);
    print_type("int", sizeof(int), INT_MAX);
    print_type("int64_t", sizeof(int64_t), INT64_MAX);
    return 0;
}
