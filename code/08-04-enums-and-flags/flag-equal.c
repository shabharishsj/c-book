#include <stdio.h>

enum {
    DOOR_OPEN = 1u << 0,
    DOOR_LOCKED = 1u << 1,
    DOOR_ALARM = 1u << 2
};

int main(void)
{
    unsigned int door = DOOR_OPEN | DOOR_ALARM;

    if (door == DOOR_ALARM) {
        printf("Alarm!\n");
    } else {
        printf("Everything is quiet.\n");
    }
    return 0;
}
