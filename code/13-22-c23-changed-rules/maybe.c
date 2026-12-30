#include <stdio.h>

#define MAYBE(type)          \
    struct maybe_##type {    \
        bool there;          \
        type value;          \
    }

static MAYBE(int) half(int number)
{
    if (number % 2 != 0) {
        return (MAYBE(int)){};
    }
    return (MAYBE(int)){.there = true, .value = number / 2};
}

static void show(MAYBE(int) result)
{
    if (result.there) {
        printf("%d\n", result.value);
    } else {
        printf("no result\n");
    }
}

int main(void)
{
    MAYBE(int) first = half(10);

    show(first);
    show(half(7));
    return 0;
}
