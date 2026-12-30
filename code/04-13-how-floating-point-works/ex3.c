#include <stdio.h>

int main(void)
{
    double weight = 0.0;
    int portions = 0;

    while (portions < 10) {
        portions++;
        weight = portions * 0.1;
    }
    printf("%d portions, %.1f kg\n", portions, weight);
    printf("full: %d\n", weight > 1.0 - 0.001 && weight < 1.0 + 0.001);
    return 0;
}
