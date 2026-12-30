#include <stdio.h>

static void show_int(int x)
{
    printf("%d\n", x);
}

static void show_double(double x)
{
    printf("%.2f\n", x);
}

static void show_text(const char *x)
{
    printf("\"%s\"\n", x);
}

#define SHOW(x) _Generic((x),  \
    int: show_int,             \
    double: show_double,       \
    char *: show_text,         \
    const char *: show_text)(x)

int main(void)
{
    const char *name = "Ada";

    SHOW(42);
    SHOW(2.5);
    SHOW("text");
    SHOW(name);
    return 0;
}
