#include <stdio.h>

int main(void)
{
    int count = 0;
    double total = 0.0;

    printf("How many? ");
    if (scanf("%d", &count) != 1 || count < 1) {
        printf("Wrong input.\n");
        return 1;
    }

    for (int i = 1; i <= count; i++) {
        double value = 0.0;

        printf("Value %d: ", i);
        if (scanf("%lf", &value) != 1) {
            printf("Wrong input.\n");
            return 1;
        }
        total += value;
    }

    printf("Average: %.1f\n", total / count);
    return 0;
}
