#include <stdio.h>

struct lamp {
    unsigned int on : 1;
    unsigned int level : 4;
};

static void set_level(struct lamp *lamp, unsigned int value)
{
    lamp->level = value & 15u;
}

int main(void)
{
    struct lamp lamp = {0};

    lamp.on = 1;
    set_level(&lamp, 9);
    printf("%s, level %d\n", lamp.on == 1 ? "on" : "off", lamp.level);
    return 0;
}
