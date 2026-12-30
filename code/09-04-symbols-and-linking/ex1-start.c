#include <stdio.h>

int value;

static int value_twice(void)
{
    return value * 2;
}

int main(void)
{
    extern int value;

    printf("%d ", value);
    value = 4;
    {
        int value = 100;

        value++;
        printf("%d ", value);
    }
    printf("%d\n", value_twice());
    return 0;
}

int value = 3;
