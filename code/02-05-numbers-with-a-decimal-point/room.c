#include <stdio.h>

int main(void)
{
    double length = 4.5;
    double width = 3.2;
    double area = length * width;

    printf("%.2f square metres\n", area);
    printf("%.2f metres of skirting board\n", 2 * (length + width));
    return 0;
}
