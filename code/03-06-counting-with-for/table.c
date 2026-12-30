#include <stdio.h>

int main(void)
{
    printf("  C     F\n");
    for (int celsius = 0; celsius <= 40; celsius += 10) {
        printf("%3d %5.1f\n", celsius, celsius * 9.0 / 5.0 + 32.0);
    }
    return 0;
}
