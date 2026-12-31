#include "board.h"
#include "keeper.h"
#include "post.h"
#include "saver.h"

bool saver_round(uint32_t wait_ms)
{
    struct message m;
    struct settings old;

    if (!post_receive(BOX_SAVER, &m, wait_ms)) {
        return false;
    }
    /* Do not wear out the memory if nothing has changed. */
    if (!keeper_load(&old) || old.target != m.as.settings.target
        || old.mode != m.as.settings.mode) {
        bool ok = keeper_save(&m.as.settings);

        post_send(BOX_TALK, &(struct message){.kind = ok ? SAVED : NOT_SAVED});
    }
    if (m.kind == SAVE_AND_RESTART) {
        board_restart();
    }
    return true;
}
