#include <stdio.h>

enum { CUTS = 5 };

/* The belt moves 2 micrometres in one microsecond. */
static void show(const char *name, const int delay_us[])
{
    int least = delay_us[0];
    int most = delay_us[0];

    printf("%s", name);
    for (int i = 0; i < CUTS; i++) {
        printf(" %.2f", delay_us[i] * 2 / 1000.0);
        least = delay_us[i] < least ? delay_us[i] : least;
        most = delay_us[i] > most ? delay_us[i] : most;
    }
    printf(" mm behind the mark, spread %.2f mm\n", (most - least) * 2 / 1000.0);
}

int main(void)
{
    const int a[CUTS] = {500, 501, 500, 502, 501};
    const int b[CUTS] = {5, 6, 210, 5, 90};

    show("A:", a);
    show("B:", b);
    return 0;
}
