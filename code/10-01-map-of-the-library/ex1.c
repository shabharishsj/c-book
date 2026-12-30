#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    div_t hours = div(3725, 3600);
    div_t minutes = div(hours.rem, 60);

    printf("%d h %d min %d s\n", hours.quot, minutes.quot, minutes.rem);
    return 0;
}
