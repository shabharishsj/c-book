#include <math.h>
#include <stdio.h>

int main(void)
{
    for (int n = 1; n <= 5; n++) {
        printf("%d tasks: %5.1f%%\n", n, 100 * n * (pow(2.0, 1.0 / n) - 1));
    }
    printf("very many: %.1f%%\n", 100 * log(2.0));
    return 0;
}
