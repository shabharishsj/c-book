#include <stdio.h>

int main(void)
{
    const int raw[] = {0, 1, 51, 128, 255};

    for (int i = 0; i < 5; i++) {
        printf("%d\n", raw[i] * 5000 / 256);
    }
    return 0;
}
