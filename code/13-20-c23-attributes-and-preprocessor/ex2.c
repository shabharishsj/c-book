#include <stdio.h>

enum { ROOM = 2 };

static int readings[ROOM];
static int count = 0;

[[nodiscard]] static bool add_reading(int value, [[maybe_unused]] int sensor)
{
    if (count == ROOM) {
        return false;
    }
    readings[count] = value;
    count++;
    return true;
}

static const char *name_of(int level)
{
    switch (level) {
    case 0:
        printf("(sensor is off) ");
        [[fallthrough]];
    case 1:
        return "low";
    default:
        return "high";
    }
}

int main(void)
{
    for (int i = 0; i < 3; i++) {
        if (!add_reading(20 + i, 1)) {
            printf("full\n");
        }
    }
    printf("%d readings, %s\n", count, name_of(0));
    return 0;
}
