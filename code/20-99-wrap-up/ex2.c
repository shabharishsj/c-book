#include <stdbool.h>
#include <stdio.h>

typedef bool alarm_function(int value, int limit, bool on);

static bool alarm(int v, int limit, bool on)
{
    return v >= limit + 5 || (on && v > limit - 5);
}

static bool m1(int v, int l, bool on) { return v > l + 5 || (on && v > l - 5); }
static bool m2(int v, int l, bool on) { return v >= l + 5 || (on && v >= l - 5); }
static bool m3(int v, int l, bool on) { (void)on; return v >= l + 5; }
static bool m4(int v, int l, bool on) { return v >= l + 5 || v > l - 5 || (on && v > l); }
static bool m5(int v, int l, bool on) { (void)l; return v >= 105 || (on && v > 95); }
static bool m6(int v, int l, bool on) { return !(v >= l + 5 || (on && v > l - 5)); }

struct test_case {
    int value;
    int limit;
    bool on;
    bool expected;
};

static const struct test_case cases[] = {
    {110, 100, false, true},
    {100, 100, true, true},
    {90, 100, true, false},
    {105, 100, false, true},            /* exactly at the upper border: m1 */
    {95, 100, true, false},             /* exactly at the lower border: m2 */
    {200, 200, false, false},           /* off stays off: m4. Another limit: m5 */
};

static bool passes(alarm_function *f)
{
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        const struct test_case *c = &cases[i];

        if (f(c->value, c->limit, c->on) != c->expected) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    alarm_function *const mutants[] = {m1, m2, m3, m4, m5, m6};
    int found = 0;

    if (!passes(alarm)) {
        printf("the right function fails: a case is wrong\n");
        return 1;
    }
    for (int i = 0; i < 6; i++) {
        if (passes(mutants[i])) {
            printf("mutant %d lives\n", i + 1);
        } else {
            found++;
        }
    }
    printf("%d of 6 found\n", found);
    return found == 6 ? 0 : 1;
}
