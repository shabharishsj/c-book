#include <stdio.h>

static bool is_even(int number)
{
    return number % 2 == 0;
}

int main(void)
{
    bool found = false;

    if (is_even(10)) {
        found = true;
    }
    printf("%d\n", found);
    return 0;
}
