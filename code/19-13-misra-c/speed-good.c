#include <stdint.h>
#include <stdio.h>

enum mode { NORMAL, SCHOOL, TOWN, REVERSE, TOWED };

static int32_t limit_speed(int32_t wanted, enum mode mode)
{
    int32_t limit;

    switch (mode) {
    case NORMAL:
        limit = 130;
        break;
    case SCHOOL:
        limit = 30;
        break;
    case TOWN:
        limit = 50;
        break;
    case REVERSE:
        limit = 10;
        break;
    case TOWED:
        limit = 50;
        break;
    default:
        limit = 0;                      /* cannot happen, so be careful */
        break;
    }
    return (wanted < limit) ? wanted : limit;
}

int main(void)
{
    static const enum mode modes[] = {NORMAL, SCHOOL, TOWN, REVERSE, TOWED};

    for (uint32_t i = 0U; i < 5U; i++) {
        (void)printf("mode %u: %d\n", (unsigned int)i, (int)limit_speed(100, modes[i]));
    }
    return 0;
}
