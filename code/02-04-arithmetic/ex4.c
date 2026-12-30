#include <stdio.h>

int main(void)
{
    int total_seconds = 7384;

    int hours = total_seconds / 3600;
    int rest = total_seconds % 3600;
    int minutes = rest / 60;
    int seconds = rest % 60;

    printf("%02d:%02d:%02d\n", hours, minutes, seconds);
    return 0;
}
