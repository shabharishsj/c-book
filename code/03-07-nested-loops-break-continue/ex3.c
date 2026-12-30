#include <stdio.h>

int main(void)
{
    for (int week = 1; week <= 3; week++) {
        int sum = 0;

        for (int run = 1; run <= 3; run++) {
            sum += week * run;
        }
        printf("week %d: %d km\n", week, sum);
    }
    return 0;
}
