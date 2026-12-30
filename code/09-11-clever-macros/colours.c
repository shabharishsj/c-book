#include <stdio.h>
#include <string.h>

enum colour {
#define COLOUR(name, rgb) COLOUR_ ## name,
#include "colours.def"
#undef COLOUR
    COLOUR_COUNT
};

static const struct {
    const char *name;
    unsigned int rgb;
} colours[COLOUR_COUNT] = {
#define COLOUR(name, rgb) [COLOUR_ ## name] = {#name, rgb},
#include "colours.def"
#undef COLOUR
};

int main(void)
{
    for (int i = 0; i < COLOUR_COUNT; i++) {
        if (strcmp(colours[i].name, "green") == 0) {
            printf("green is number %d, %06x\n", i, colours[i].rgb);
        }
    }
    return 0;
}
