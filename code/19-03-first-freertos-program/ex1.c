#include <stdio.h>

#define configTICK_RATE_HZ 100
#define pdMS_TO_TICKS(ms) ((ms) * configTICK_RATE_HZ / 1000)

int main(void)
{
    const int times[] = {1000, 250, 25, 10, 5};

    for (int i = 0; i < 5; i++) {
        int ticks = pdMS_TO_TICKS(times[i]);

        printf("%d ms: %d ticks, sleeps for %d ms\n", times[i], ticks, ticks * 10);
    }
    return 0;
}
