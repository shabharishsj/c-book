#include <stdio.h>

static void record(int first, int every)
{
    for (int time = first; time < first + 8 * every; time += every) {
        putchar(time % 10 < 5 ? '1' : '0');
    }
    putchar('\n');
}

int main(void)
{
    record(0, 5);
    record(2, 10);
    record(7, 10);
    record(0, 11);
    return 0;
}
