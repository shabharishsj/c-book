#include <stdio.h>

#define SENSORS 3
#define SCALE 0.5
#define TO_VOLTS(raw) ((raw) * SCALE)
#define LARGER(a, b) ((a) > (b) ? (a) : (b))
#define FOR_EACH(i) for (int i = 0; i < SENSORS; i++)

int main(void)
{
    const int raw[SENSORS] = {4, 10, 6};
    double highest = 0.0;

    FOR_EACH(i) {
        highest = LARGER(highest, TO_VOLTS(raw[i]));
    }
    printf("%.1f V\n", highest);
    return 0;
}
