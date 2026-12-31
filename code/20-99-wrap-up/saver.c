#include "board.h"
#include "keeper.h"
#include "post.h"
#include "saver.h"

enum { TRIES = 3 };

bool saver_round(uint32_t wait_ms)
{
    struct message m;
    bool ok = false;

    if (!post_receive(BOX_SAVER, &m, wait_ms)) {
        return false;
    }
    for (int i = 0; i < TRIES && !ok; i++) {
        ok = keeper_save(&m.as.settings);       /* writes only if something is new */
    }
    post_send(BOX_TALK, &(struct message){.kind = ok ? SAVED : NOT_SAVED});
    if (m.kind == SAVE_AND_RESTART) {
        board_restart();
    }
    return true;
}
