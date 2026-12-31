#include <stdio.h>

int main(void)
{
    const int speeds[] = {9600, 115200, 1000000};

    for (int i = 0; i < 3; i++) {
        int bytes_per_second = speeds[i] / 10;

        printf("%d %d us\n", bytes_per_second, 1000000 / bytes_per_second);
    }
    return 0;
}
