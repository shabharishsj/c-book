#include <stdio.h>

struct lamp {
    int on : 1;
    unsigned int level : 3;
};

static void set_level(unsigned int *level, unsigned int value)
{
    *level = value;
}

int main(void)
{
    struct lamp lamp = {0};

    lamp.on = 1;
    set_level(&lamp.level, 9);
    printf("%s, level %d\n", lamp.on == 1 ? "on" : "off", lamp.level);
    return 0;
}
