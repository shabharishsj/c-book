#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int day = 6;
    int hour = 13;

    bool open_weekday = day >= 1 && day <= 5 && hour >= 9 && hour < 18;
    bool open_saturday = day == 6 && hour >= 10 && hour < 14;

    if (open_weekday || open_saturday) {
        printf("open\n");
    } else {
        printf("closed\n");
    }
    return 0;
}
