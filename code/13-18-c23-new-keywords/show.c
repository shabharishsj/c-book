#include <stddef.h>
#include <stdio.h>

static void show_int(int number)
{
    printf("the number %d\n", number);
}

static void show_address(const int *p)
{
    printf("%s\n", p == nullptr ? "no address" : "an address");
}

static void show_nothing(nullptr_t)
{
    printf("nothing\n");
}

#define show(x) _Generic((x),    \
        int: show_int,           \
        int *: show_address,     \
        nullptr_t: show_nothing)(x)

int main(void)
{
    int value = 7;
    int *p = nullptr;

    show(value);
    show(&value);
    show(p);
    show(0);
    show(nullptr);
    return 0;
}
