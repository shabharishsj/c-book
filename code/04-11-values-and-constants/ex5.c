#include <stdio.h>

enum { TOO_COLD, NORMAL, FEVER, HIGH_FEVER };

enum { NORMAL_FROM = 36, FEVER_FROM = 38, HIGH_FEVER_FROM = 41 };

enum { FIRST = 34, LAST = 40, STEP = 2 };

int fever_level(int temperature)
{
    if (temperature >= HIGH_FEVER_FROM) {
        return HIGH_FEVER;
    }
    if (temperature >= FEVER_FROM) {
        return FEVER;
    }
    if (temperature >= NORMAL_FROM) {
        return NORMAL;
    }
    return TOO_COLD;
}

int main(void)
{
    for (int temperature = FIRST; temperature <= LAST; temperature += STEP) {
        printf("%d: %d\n", temperature, fever_level(temperature));
    }
    return 0;
}
