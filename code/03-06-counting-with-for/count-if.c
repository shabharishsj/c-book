#include <stdio.h>

int main(void)
{
    int count = 0;

    for (int i = 1; i <= 100; i++) {
        if (i % 7 == 0) {
            count++;
        }
    }

    printf("%d numbers can be divided by 7.\n", count);
    return 0;
}
