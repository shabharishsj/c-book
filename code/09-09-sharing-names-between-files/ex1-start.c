#include <stdio.h>

static int n = 10;

static int next(void)
{
    static int n = 0;

    n++;
    return n;
}

static void change(void)
{
    n += 5;
}

static void show(void)
{
    printf("%d\n", n);
}

int main(void)
{
    int n = 100;

    next();
    change();
    printf("%d %d\n", n, next());
    show();
    return 0;
}
