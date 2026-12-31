#include <stdio.h>

#include "parking.h"

int calc(int t, int d, int f);          /* the old one, only for this test */

int main(void)
{
    int compared = 0;
    int different = 0;

    for (int minutes = 0; minutes <= 24 * 60; minutes++) {
        for (int day = 1; day <= 7; day++) {
            for (int resident = 0; resident <= 1; resident++) {
                int before = calc(minutes, day, resident);
                int after = parking_price_cents(minutes, (enum weekday)day, resident == 1);

                compared++;
                if (before != after) {
                    different++;
                    printf("%d min, day %d, resident %d: %d, now %d\n",
                           minutes, day, resident, before, after);
                }
            }
        }
    }
    printf("%d compared, %d different\n", compared, different);
    return different == 0 ? 0 : 1;
}
