#include <stdalign.h>
#include <stddef.h>
#include <stdio.h>

/* ---- public ---- */
enum { TIMER_BYTES = 16 };

struct timer_memory {
    alignas(max_align_t) unsigned char bytes[TIMER_BYTES];
};
struct timer;

struct timer *timer_init(struct timer_memory *memory, int seconds);
int timer_tick(struct timer *t);

int main(void)
{
    struct timer_memory memory;
    struct timer *t = timer_init(&memory, 2);

    printf("%d ", timer_tick(t));
    printf("%d ", timer_tick(t));
    printf("%d\n", timer_tick(t));
    return 0;
}

/* ---- private ---- */
struct timer {
    int left;
    int total;
};

_Static_assert(sizeof(struct timer) <= TIMER_BYTES, "TIMER_BYTES is too small");

struct timer *timer_init(struct timer_memory *memory, int seconds)
{
    struct timer *t = (struct timer *)memory->bytes;

    t->left = seconds;
    t->total = seconds;
    return t;
}

int timer_tick(struct timer *t)
{
    if (t->left > 0) {
        t->left--;
    }
    return t->left;
}
