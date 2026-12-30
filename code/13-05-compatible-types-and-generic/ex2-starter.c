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

#define MAX(a, b) max_int(0, 0)     /* your code here */

int main(void)
{
    int i = 5;

    printf("%g\n", (double)MAX(i++, 3));
    printf("%d\n", i);
    printf("%g\n", (double)MAX(2.5, 2.75));
    (void)max_double;
    (void)max_text;
    return 0;
}
