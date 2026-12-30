#include "ex4-bar.h"

void make_bar(char *out, int width, int percent)
{
    if (percent < 0) {
        percent = 0;
    } else if (percent > 100) {
        percent = 100;
    }

    int filled = width * percent / 100;

    for (int i = 0; i < width; i++) {
        out[i] = i < filled ? '#' : '.';
    }
    out[width] = '\0';
}
