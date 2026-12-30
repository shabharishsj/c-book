#include <stdio.h>

#define CUPS = 4
#define NORMAL 6;
#define EXTRA 1

int main(void)
{
    const int strength = 1;
    const int grams;
    const int STRONG = 1;

    grams = CUPS * (NORMAL + EXTRA);

    switch (strength) {
    case STRONG:
        printf("strong: %d g for %d cups\n", grams, CUPS);
        break;
    default:
        printf("normal\n");
        break;
    }
    return 0;
}
