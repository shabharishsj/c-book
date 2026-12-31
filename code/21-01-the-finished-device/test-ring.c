#include "check.h"
#include "ring.h"
#include "samples.h"

static void test_ring(void)
{
    static struct ring r;
    char c = '?';

    CHECK_INT(false, ring_take(&r, &c));
    CHECK_INT('?', c);
    for (int i = 0; i < RING_SIZE; i++) {
        CHECK_INT(true, ring_put(&r, (char)('A' + i % 26)));
    }
    CHECK_INT(false, ring_put(&r, '!'));            /* full */
    CHECK_INT(1, r.lost);
    CHECK_INT(true, ring_take(&r, &c));
    CHECK_INT('A', c);                              /* the oldest is still there */
    CHECK_INT(true, ring_put(&r, 'z'));
    for (int i = 1; i < RING_SIZE; i++) {
        ring_take(&r, &c);
    }
    CHECK_INT('A' + (RING_SIZE - 1) % 26, c);
    CHECK_INT(true, ring_take(&r, &c));
    CHECK_INT('z', c);
    CHECK_INT(false, ring_take(&r, &c));
}

/* After many years, the counters begin again at 0. */
static void test_overflow(void)
{
    static struct ring r = {.in = UINT32_MAX, .out = UINT32_MAX};
    char c = '?';

    CHECK_INT(true, ring_put(&r, 'a'));
    CHECK_INT(true, ring_put(&r, 'b'));
    CHECK_INT(true, ring_take(&r, &c));
    CHECK_INT('a', c);
    CHECK_INT(true, ring_take(&r, &c));
    CHECK_INT('b', c);
    CHECK_INT(false, ring_take(&r, &c));
}

static void test_samples(void)
{
    struct samples s;

    samples_clear(&s);
    CHECK_INT(0, samples_stored(&s));
    samples_add(&s, 50);
    samples_add(&s, SAMPLE_MISSING);
    samples_add(&s, -12);
    CHECK_INT(3, samples_stored(&s));
    CHECK_INT(50, samples_get(&s, 0));
    CHECK_INT(SAMPLE_MISSING, samples_get(&s, 1));
    CHECK_INT(-12, s.lowest);
    CHECK_INT(50, s.highest);
    for (int i = 0; i < 100; i++) {
        samples_add(&s, i % 40);
    }
    CHECK_INT(SAMPLES, samples_stored(&s));
    CHECK_INT(12, samples_get(&s, 0));
    CHECK_INT(19, samples_get(&s, SAMPLES - 1));
    CHECK_INT(-12, s.lowest);                       /* not forgotten */
}

int main(void)
{
    test_ring();
    test_overflow();
    test_samples();
    return check_result("ring and samples");
}
