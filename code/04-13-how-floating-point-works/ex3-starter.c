#include <stdio.h>

int main(void)
{
    float weight = 0.0F;
    int portions = 0;

    while (weight != 1.0F) {
        weight += 0.1F;
        portions++;
    }
    printf("%d portions, %.1f kg\n", portions, weight);
    printf("full: %d\n", weight == 1.0);
    return 0;
}
