#include <stdio.h>

double average(int total, int count)
{
    if (count == 0) {
        return 0.0;
    }
    return (double)total / count;
}

int main(void)
{
    printf("%.2f\n", average(11, 4));
    printf("%.2f\n", average(0, 0));
    return 0;
}
