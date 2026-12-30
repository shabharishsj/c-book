#include <stdio.h>

int main(void)
{
    int number = 1000003;
    int slow = 0;
    int fast = 0;

    for (int i = 2; i < number; i++) {
        slow++;
        if (number % i == 0) {
            break;
        }
    }
    for (int i = 2; i * i <= number; i++) {
        fast++;
        if (number % i == 0) {
            break;
        }
    }

    printf("slow: %d steps\n", slow);
    printf("fast: %d steps\n", fast);
    return 0;
}
