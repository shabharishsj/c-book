#include <stdio.h>
#include "button.h"

enum { STEP = 5, LEAST = 50, MOST = 300 };

struct panel {
    struct button warmer;
    struct button colder;
    int target;
};

/* Called once per millisecond. */
static void buttons_round(struct panel *p, bool raw_warmer, bool raw_colder)
{
    enum button_event warmer = button_update(&p->warmer, raw_warmer);
    enum button_event colder = button_update(&p->colder, raw_colder);

    if (warmer == BUTTON_PRESSED && !p->colder.down && p->target + STEP <= MOST) {
        p->target += STEP;
    }
    if (colder == BUTTON_PRESSED && !p->warmer.down && p->target - STEP >= LEAST) {
        p->target -= STEP;
    }
}

static void hold(struct panel *p, bool warmer, bool colder, int ms)
{
    for (int i = 0; i < ms; i++) {
        buttons_round(p, warmer, colder);
    }
}

int main(void)
{
    struct panel p = {.target = 290};

    for (int i = 0; i < 3; i++) {
        hold(&p, true, false, 100);
        hold(&p, false, false, 100);
        printf("%d\n", p.target);
    }
    hold(&p, false, true, 100);
    printf("%d\n", p.target);
    hold(&p, true, true, 100);
    hold(&p, false, false, 100);
    printf("%d\n", p.target);
    return 0;
}
