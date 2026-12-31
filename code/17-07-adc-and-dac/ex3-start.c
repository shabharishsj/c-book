#include <stdio.h>

static int value;

static int filter(int raw)
{
    value += (raw - value) / 8;
    return value;
}

int main(void)
{
    int result = 0;

    for (int i = 0; i < 200; i++) {
        result = filter(1000);
    }
    printf("%d\n", result);
    return 0;
}
