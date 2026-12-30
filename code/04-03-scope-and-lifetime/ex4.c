#include <stdio.h>

int larger(int a, int b)
{
    return a > b ? a : b;
}

int smaller(int a, int b)
{
    return a < b ? a : b;
}

int main(void)
{
    int first = 0;

    printf("Five temperatures: ");
    if (scanf("%d", &first) != 1) {
        return 1;
    }

    int highest = first;
    int lowest = first;

    for (int i = 2; i <= 5; i++) {
        int temperature = 0;

        if (scanf("%d", &temperature) != 1) {
            return 1;
        }
        highest = larger(highest, temperature);
        lowest = smaller(lowest, temperature);
    }

    printf("highest %d, lowest %d, difference %d\n", highest, lowest, highest - lowest);
    return 0;
}
