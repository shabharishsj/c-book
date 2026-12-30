#include <stdio.h>

int main(void)
{
    double celsius = 20.0;
    double fahrenheit = 9.0 / 5.0 * celsius + 32.0;

    printf("%.1f\n", fahrenheit);
    return 0;
}
