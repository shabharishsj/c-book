#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

#define STEP_MS 10

static int now_ms;              /* the played time */
static int ready_at_ms;         /* from then on, the board answers */
static int questions;

static void pause_ms(int ms)
{
    now_ms += ms;
}

static bool has_answer(void)
{
    questions++;
    return now_ms >= ready_at_ms;
}

/* Asks at once, and then every STEP_MS.
   Returns false if there is no answer after limit_ms.
   The last question is asked exactly at limit_ms. */
static bool wait_for_answer(int limit_ms)
{
    for (int waited = 0;; waited += STEP_MS) {
        if (has_answer()) {
            return true;
        }
        if (waited + STEP_MS > limit_ms) {
            return false;
        }
        pause_ms(STEP_MS);
    }
}

static void board_starts(int needs_ms)
{
    now_ms = 0;
    questions = 0;
    ready_at_ms = needs_ms;
}

int main(void)
{
    board_starts(0);
    assert(wait_for_answer(50) && now_ms == 0 && questions == 1);
    board_starts(25);
    assert(wait_for_answer(50) && now_ms == 30 && questions == 4);
    board_starts(50);
    assert(wait_for_answer(50) && now_ms == 50 && questions == 6);
    board_starts(51);
    assert(!wait_for_answer(50) && now_ms == 50 && questions == 6);
    printf("All tests passed.\n");
    return 0;
}
