#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    div_t time = div(135, 60);

    printf("135 minutes are %d h %d min\n", time.quot, time.rem);
    printf("distance from 3 to 10: %d\n", abs(3 - 10));
    return 0;
}
