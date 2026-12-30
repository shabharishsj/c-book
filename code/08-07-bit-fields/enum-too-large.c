#include <stdio.h>

enum colour { COLOUR_RED, COLOUR_GREEN, COLOUR_BLUE, COLOUR_WHITE, COLOUR_BLACK };

struct pixel {
    unsigned int colour : 2;
    unsigned int bright : 1;
};

int main(void)
{
    struct pixel p = {0};
    enum colour wanted = COLOUR_BLACK;

    p.colour = wanted;
    printf("%s\n", p.colour == COLOUR_RED ? "red" : "not red");
    return 0;
}
