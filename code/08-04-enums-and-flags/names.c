#include <stdio.h>

enum light {
    LIGHT_RED,
    LIGHT_YELLOW,
    LIGHT_GREEN,
    LIGHT_COUNT         /* always last: the number of possibilities */
};

static const char *light_name(enum light light)
{
    static const char *const names[LIGHT_COUNT] = {
        [LIGHT_RED] = "red",
        [LIGHT_YELLOW] = "yellow",
        [LIGHT_GREEN] = "green"
    };

    if ((unsigned int)light >= LIGHT_COUNT || names[light] == NULL) {
        return "?";
    }
    return names[light];
}

int main(void)
{
    for (int i = 0; i <= LIGHT_COUNT; i++) {
        printf("%s ", light_name(i));
    }
    printf("\n");
    return 0;
}
