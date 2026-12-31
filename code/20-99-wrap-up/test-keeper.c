/* Lets every single access to the memory fail once, and asks each time:
   does the keeper tell the truth? */
#include <stdio.h>

#include "board-mock.h"
#include "keeper.h"

static const struct settings first = {.target = 200, .mode = MODE_AUTO};
static const struct settings second = {.target = 215, .mode = MODE_FROST};

static bool same(struct settings a, struct settings b)
{
    return a.target == b.target && a.mode == b.mode;
}

/* The memory contains first, then second. Now first is to be saved again.
   Returns 1 if the keeper has lied. */
static int try_failure(int call, bool stays_broken, bool *was_reached)
{
    struct settings found = {0};

    board_reset();
    keeper_save(&first);
    keeper_save(&second);

    board_fail(call, stays_broken);
    bool says_saved = keeper_save(&first);

    *was_reached = board.memory_calls >= call;
    board_fail(0, false);                       /* a restart: everything works again */
    if (!keeper_load(&found)) {
        printf("access %d fails: nothing can be loaded any more\n", call);
        return 1;
    }
    if (says_saved && !same(found, first)) {
        printf("access %d fails: \"saved\", but after a restart: %d\n", call, found.target);
        return 1;
    }
    if (!same(found, first) && !same(found, second)) {
        printf("access %d fails: something new: %d\n", call, found.target);
        return 1;
    }
    return 0;
}

int main(void)
{
    int tried = 0;
    int lies = 0;

    for (int stays_broken = 0; stays_broken <= 1; stays_broken++) {
        bool was_reached = true;

        for (int call = 1; was_reached; call++) {
            lies += try_failure(call, stays_broken == 1, &was_reached);
            tried++;
        }
    }
    printf("%d failures tried, %d lies\n", tried, lies);
    return lies == 0 ? 0 : 1;
}
