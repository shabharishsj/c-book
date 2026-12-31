#include "app.h"
#include "board.h"

int main(void)
{
    static struct app app;
    bool by_watchdog = board_start();

    app_start(&app, by_watchdog, board_ms());
    for (;;) {
        bool busy = app_step(&app, board_ms());

        board_feed();                   /* only here, after a complete round */
        if (!busy) {
            board_sleep();
        }
    }
}
