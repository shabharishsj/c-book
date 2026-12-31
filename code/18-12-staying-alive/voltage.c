#include <stdio.h>

enum { WARNING = 2900, LOW = 2400, OK = 2500 };         /* millivolts */

int main(void)
{
    static const int supply[] = {3300, 3000, 2850, 2700, 2450, 2380, 2430, 2390, 2520, 3300};
    enum { RUNNING, WARNED, RESET } state = RUNNING;

    for (size_t i = 0; i < sizeof supply / sizeof supply[0]; i++) {
        int mv = supply[i];

        printf("%zu ms: %d mV", i, mv);
        if (state != RESET && mv < LOW) {
            state = RESET;
            printf(", held in reset");
        } else if (state == RUNNING && mv < WARNING) {
            state = WARNED;
            printf(", warning: motor off, finish writing");
        } else if (state == RESET && mv >= OK) {
            state = RUNNING;
            printf(", starts anew");
        }
        printf("\n");
    }
    return 0;
}
