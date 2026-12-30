#include <stdio.h>

enum light {
    LIGHT_RED,
    LIGHT_YELLOW,
    LIGHT_GREEN
};

enum light next_light(enum light now)
{
    switch (now) {
    case LIGHT_RED:
        return LIGHT_GREEN;
    case LIGHT_GREEN:
        return LIGHT_YELLOW;
    case LIGHT_YELLOW:
        return LIGHT_RED;
    }
    return LIGHT_RED;
}

int main(void)
{
    enum light light = LIGHT_RED;

    for (int i = 0; i < 4; i++) {
        printf("%d ", light);
        light = next_light(light);
    }
    printf("\n");
    return 0;
}
