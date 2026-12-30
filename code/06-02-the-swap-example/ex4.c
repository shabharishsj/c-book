#include <stdio.h>

void split_time(int total, int *hours, int *minutes, int *seconds)
{
    *hours = total / 3600;
    *minutes = total % 3600 / 60;
    *seconds = total % 60;
}

int main(void)
{
    int h = 0;
    int m = 0;
    int s = 0;

    split_time(3725, &h, &m, &s);
    printf("%d h %d min %d s\n", h, m, s);
    return 0;
}
