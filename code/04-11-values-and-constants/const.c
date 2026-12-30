#include <stdio.h>

int main(void)
{
    const int seats = 48;
    const double tax_rate = 0.19;
    int sold = 31;

    printf("free seats: %d\n", seats - sold);
    printf("tax on 10.00: %.2f\n", 10.0 * tax_rate);
    return 0;
}
