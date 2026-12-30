#include <stdio.h>

struct day {
    const char *name;
    double degrees;
}

int main(void)
{
    struct day week[3] = {{"Monday", 19.0}, {24.5, "Tuesday"}, {"Wednesday", 21.0}};
    day warmest = week[0];

    for (int i = 1; i < 3; i++) {
        if (week.degrees[i] > warmest.degrees) {
            warmest = week[i];
        }
    }
    printf("%s %.1f\n", warmest.name, warmest.degrees);
    return 0;
}
