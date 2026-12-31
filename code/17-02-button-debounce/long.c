#include <stdio.h>
#include "button.h"

enum { LONG = 1000 };                           /* ms */

struct press {
    struct button button;
    int held;                                   /* ms since "pressed" */
};

/* Called once per millisecond. */
static void update(struct press *p, bool raw, int now)
{
    switch (button_update(&p->button, raw)) {
    case BUTTON_PRESSED:
        p->held = 0;
        break;
    case BUTTON_RELEASED:
        if (p->held < LONG) {
            printf("%d ms: short press\n", now);
        }
        break;
    case BUTTON_NOTHING:
        if (p->button.down) {
            p->held++;
            if (p->held == LONG) {              /* exactly once */
                printf("%d ms: long press\n", now);
            }
        }
        break;
    }
}

int main(void)
{
    struct press p = {0};

    for (int ms = 0; ms < 3000; ms++) {
        bool raw = (ms >= 100 && ms < 250) || (ms >= 500 && ms < 2000);

        update(&p, raw, ms);
    }
    return 0;
}
