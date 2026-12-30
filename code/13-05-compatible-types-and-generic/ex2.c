#include <stdio.h>
#include <string.h>

static int max_int(int a, int b)
{
    return a > b ? a : b;
}

static double max_double(double a, double b)
{
    return a > b ? a : b;
}

/* The one that comes later in the dictionary. */
static const char *max_text(const char *a, const char *b)
{
    return strcmp(a, b) > 0 ? a : b;
}

#define MAX(a, b) _Generic((a), \
    int: max_int,               \
    double: max_double,         \
    char *: max_text,           \
    const char *: max_text)((a), (b))

int main(void)
{
    int i = 5;

    printf("%g\n", (double)MAX(i++, 3));
    printf("%d\n", i);
    printf("%g\n", (double)MAX(2.5, 2.75));
    printf("%s\n", MAX("Ada", "Grace"));
    return 0;
}
