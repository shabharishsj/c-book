#include <stdio.h>
#include "alive.h"

enum { LIMIT = 250 };                           /* ms without food */

int main(void)
{
    int last_fed = 0;

    for (int ms = 0; ms < 2000; ms += 10) {     /* the main loop */
        if (ms % 50 == 0 && ms < 300) {
            alive_report(ALIVE_SENSOR);
        }
        if (ms % 20 == 0) {
            alive_report(ALIVE_CONTROL);
        }
        if (ms % 100 == 0) {
            alive_report(ALIVE_RADIO);
        }
        if (alive_all()) {
            last_fed = ms;
        }
        if (ms - last_fed >= LIMIT) {
            printf("%d ms: reset, last fed at %d, missing: %s\n", ms, last_fed,
                   alive_missing() == 1u << ALIVE_SENSOR ? "only the sensor" : "others");
            return 0;
        }
    }
    printf("no reset\n");
    return 0;
}
