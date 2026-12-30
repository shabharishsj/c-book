#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int temperature = 80;
    int door = 2;    // 1 is open, 2 is closed

    bool alarm = temperature >= 100;
    bool door_closed = (door == 2);

    printf("alarm: %d\n", alarm);
    printf("door closed: %d\n", door_closed);
    printf("temperature: %d\n", temperature);
    return 0;
}
