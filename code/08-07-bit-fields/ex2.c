#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

struct stamp {
    unsigned int day : 5;
    unsigned int hour : 5;
    unsigned int minute : 6;
    unsigned int second : 6;
    unsigned int summer : 1;
};

/* Returns false, and changes nothing, if a value is not valid. */
static bool stamp_set(struct stamp *s, int day, int hour, int minute, int second)
{
    if (day < 1 || day > 31 || hour < 0 || hour > 23
        || minute < 0 || minute > 59 || second < 0 || second > 59) {
        return false;
    }
    s->day = (unsigned int)day & 31u;
    s->hour = (unsigned int)hour & 31u;
    s->minute = (unsigned int)minute & 63u;
    s->second = (unsigned int)second & 63u;
    return true;
}

int main(void)
{
    struct stamp s = {0};

    assert(sizeof s == 4);
    assert(stamp_set(&s, 31, 23, 59, 58));
    s.summer = true;
    assert(!stamp_set(&s, 32, 0, 0, 0));
    assert(!stamp_set(&s, 1, 24, 0, 0));
    assert(!stamp_set(&s, 1, 0, 0, -1));
    printf("%d. %d:%d:%d %s\n", s.day, s.hour, s.minute, s.second,
           s.summer ? "summer" : "winter");
    return 0;
}
