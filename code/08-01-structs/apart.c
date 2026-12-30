#include <stdio.h>

int main(void)
{
    const char *names[] = {"Ada", "Bob", "Mia"};
    double seconds[] = {14.2, 12.9, 13.5};

    /* sort the times */
    for (int i = 0; i < 3; i++) {
        for (int k = i + 1; k < 3; k++) {
            if (seconds[k] < seconds[i]) {
                double kept = seconds[i];

                seconds[i] = seconds[k];
                seconds[k] = kept;
            }
        }
    }
    for (int i = 0; i < 3; i++) {
        printf("%d. %s %.1f\n", i + 1, names[i], seconds[i]);
    }
    return 0;
}
