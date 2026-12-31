#include "board.h"
#include "control.h"
#include "keeper.h"
#include "post.h"
#include "saver.h"
#include "sim.h"
#include "talk.h"

enum { TOO_MANY = 3 };

/* On the PC, there are no tasks. One loop calls the three parts in turn. */
int main(void)
{
    static struct control control;
    static struct talk talk;

    while (sim_is_on()) {
        struct board_past past = board_start();
        struct settings settings = {.target = START_TARGET, .mode = MODE_AUTO};
        bool found = keeper_load(&settings);
        bool safe_mode = past.in_a_row >= TOO_MANY;

        talk_start(&talk, past, found ? &settings : 0, safe_mode);
        control_start(&control, settings, safe_mode, board_ms());
        while (sim_is_on() && !sim_has_restarted()) {
            char c = 0;
            bool busy = false;

            control_step(&control, board_ms());
            busy = control_answer(&control, board_ms());
            busy = talk_round(&talk, 0) || busy;
            busy = saver_round(0) || busy;
            if (!busy && sim_read(&c)) {
                post_send(BOX_TALK, &(struct message){.kind = CHARACTER, .as.value = c});
                busy = true;
            }
            if (!busy) {
                sim_sleep();
            }
        }
        while (talk_round(&talk, 0)) {
            /* print what is still in the box */
        }
    }
    return 0;
}
