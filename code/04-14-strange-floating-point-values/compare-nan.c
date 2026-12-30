#include <math.h>
#include <stdio.h>

int main(void)
{
    double x = NAN;

    if (x == NAN) {
        printf("not a number\n");
    } else {
        printf("everything is fine\n");
    }
    return 0;
}
