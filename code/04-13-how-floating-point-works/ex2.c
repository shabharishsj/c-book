#include <stdio.h>

int main(void)
{
    for (int i = 0; i <= 10; i++) {
        double x = i / 10.0;

        printf("%.1f %.2f\n", x, x * x);
    }
    return 0;
}
