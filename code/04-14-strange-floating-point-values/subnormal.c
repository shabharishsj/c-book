#include <float.h>
#include <stdio.h>

int main(void)
{
    double x = DBL_MIN;
    int steps = 0;

    while (x > 0.0) {
        x /= 2.0;
        steps++;
    }
    printf("%d halvings until 0\n", steps);
    printf("%e\n", DBL_MIN / 4503599627370496.0);
    return 0;
}
