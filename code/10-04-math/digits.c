#include <math.h>
#include <stdio.h>

int main(void)
{
    double price = 0.29;
    double number = 1000.0;

    printf("%d cents\n", (int)(price * 100.0));
    /* the logarithm with base 10 of 1000 should be 3 */
    printf("10 to the power of %d is %.0f\n",
           (int)(log(number) / log(10.0)), number);
    return 0;
}
