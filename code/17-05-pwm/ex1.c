#include <stdio.h>

int main(void)
{
    const int reload = 7;
    const int compare = 3;

    for (int beat = 0; beat < 16; beat++) {
        putchar(beat % (reload + 1) < compare ? '#' : '.');
    }
    putchar('\n');
    return 0;
}
