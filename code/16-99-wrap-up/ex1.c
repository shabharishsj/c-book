#include "app.h"
#include "board.h"

static struct app app;

int main(void)
{
    board_start();
    app_start(&app);
    while (board_is_on()) {
        if (!app_round(&app)) {
            board_sleep();
        }
    }
    return 0;
}
