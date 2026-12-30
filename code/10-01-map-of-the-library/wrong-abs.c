#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    double difference = 19.4 - 20.0;

    printf("%.1f degrees away from the target\n", (double)abs(difference));
    return 0;
}
