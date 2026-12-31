#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "hazard.h"

enum { MINE = 1u << 0, OTHER = 1u << 7, MOMENTS = 10 };

static int reads_left;
static bool has_come;

static void on_interrupt(void)
{
    reads_left--;
    if (reads_left > 0) {
        interrupt_in_the_gap(on_interrupt);     /* not yet */
        return;
    }
    reg_write(SET, OTHER);
    has_come = true;
}

static void simple(void)
{
    reg_write(OUT, reg_read(OUT) | MINE);
}

static void locked(void)
{
    interrupts_off();
    reg_write(OUT, reg_read(OUT) | MINE);
    interrupts_on();
}

static void with_set(void)
{
    reg_write(SET, MINE);
}

/* true if nothing is lost when the interrupt comes after this read. */
static bool survives(void (*function)(void), int moment)
{
    reg_write(OUT, 0);
    reads_left = moment;
    has_come = false;
    interrupt_in_the_gap(on_interrupt);
    function();
    while (!has_come) {
        reg_read(FLAGS);                        /* let it come now */
    }
    return reg_read(OUT) == (MINE | OTHER);
}

int main(int argc, char *argv[])
{
    static const struct {
        const char *name;
        void (*function)(void);
    } candidates[] = {{"simple", simple}, {"locked", locked}, {"set", with_set}};
    void (*function)(void) = NULL;
    bool ok = true;

    for (size_t i = 0; argc == 2 && i < 3; i++) {
        if (strcmp(argv[1], candidates[i].name) == 0) {
            function = candidates[i].function;
        }
    }
    if (function == NULL) {
        fprintf(stderr, "Usage: ex5 simple|locked|set\n");
        return 2;
    }
    for (int moment = 1; moment <= MOMENTS; moment++) {
        if (!survives(function, moment)) {
            printf("lost at read %d\n", moment);
            ok = false;
        }
    }
    printf("%s\n", ok ? "ok" : "broken");
    return ok ? 0 : 1;
}
