#include <stdio.h>

int main(void)
{
    int largest = 0;

    for (int i = 1; i <= 5; i++) {
        int value = i * (6 - i);
        if (value > largest) {
            int largest = value;
            printf("new largest: %d\n", largest);
        }
    }
    printf("result: %d\n", largest);
    return 0;
}
