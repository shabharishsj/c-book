#include <stdio.h>

enum { MOST = 1000, HEAVIEST = 10000 };

/* The number of days that are needed with this load. No parcel is heavier than it. */
static int days_needed(const int *weights, int n, int load)
{
    int days = 1;
    int on_truck = 0;

    for (int i = 0; i < n; i++) {
        if (on_truck + weights[i] > load) {
            days++;
            on_truck = 0;
        }
        on_truck += weights[i];
    }
    return days;
}

int main(void)
{
    int weights[MOST];
    int days = 0;
    int n = 0;
    int low = 0;                /* the heaviest parcel: perhaps too little */
    int high = 0;               /* the sum: certainly enough */

    if (scanf("%d %d", &days, &n) != 2 || days < 1 || n < 1 || n > MOST) {
        return 1;
    }
    for (int i = 0; i < n; i++) {
        if (scanf("%d", &weights[i]) != 1 || weights[i] < 1 || weights[i] > HEAVIEST) {
            return 1;
        }
        high += weights[i];
        if (weights[i] > low) {
            low = weights[i];
        }
    }
    while (low < high) {
        int middle = low + (high - low) / 2;

        if (days_needed(weights, n, middle) > days) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    printf("%d\n", low);
    return 0;
}
