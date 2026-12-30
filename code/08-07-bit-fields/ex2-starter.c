#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

struct stamp {
    /* your code here */
};

/* Returns false, and changes nothing, if a value is not valid. */
static bool stamp_set(struct stamp *s, int day, int hour, int minute, int second)
{
    /* your code here */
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
