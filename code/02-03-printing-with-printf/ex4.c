#include <stdio.h>

int main(void)
{
    int hours = 7;
    int minutes = 5;
    int seconds = 9;

    printf("%02d:%02d:%02d\n", hours, minutes, seconds);
    printf("%d h %d min %d s\n", hours, minutes, seconds);
    printf("Seconds: |%3d|\n", seconds);
    return 0;
}
