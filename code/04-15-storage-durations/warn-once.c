#include <stdbool.h>
#include <stdio.h>

void warn_battery_low(void)
{
    static bool already_warned = false;

    if (!already_warned) {
        printf("Warning: battery low\n");
        already_warned = true;
    }
}

int main(void)
{
    for (int second = 0; second < 1000; second++) {
        warn_battery_low();
    }
    return 0;
}
