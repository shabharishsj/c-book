#include <stdio.h>

int main(void)
{
    float sum = 0.0F;
    float lost = 0.0F;

    for (int i = 0; i < 1000000; i++) {
        float value = 0.1F - lost;
        float next = sum + value;

        lost = (next - sum) - value;
        sum = next;
    }
    printf("%.6f\n", sum);
    return 0;
}
