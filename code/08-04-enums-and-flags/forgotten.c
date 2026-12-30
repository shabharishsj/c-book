#include <stdio.h>

enum light {
    LIGHT_RED,
    LIGHT_YELLOW,
    LIGHT_GREEN,
    LIGHT_BLINKING
};

static const char *light_name(enum light light)
{
    switch (light) {
    case LIGHT_RED:
        return "red";
    case LIGHT_YELLOW:
        return "yellow";
    case LIGHT_GREEN:
        return "green";
    }
    return "?";
}

int main(void)
{
    printf("%s\n", light_name(LIGHT_BLINKING));
    return 0;
}
