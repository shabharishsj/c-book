#include "app.h"
#include "board.h"

static struct app app;

int main(void)
{
    app_start(&app, board_start());
    while (board_is_on()) {
        if (!app_round(&app)) {
            board_sleep();
        }
    }
    return 0;
}
