#include <signal.h>
#include <stdio.h>

static volatile sig_atomic_t stop = 0;

static void on_stop(int signal_number)
{
    (void)signal_number;
    stop = 1;
}

int main(void)
{
    int page = 0;

    signal(SIGINT, on_stop);
    signal(SIGTERM, SIG_IGN);
    while (page < 5 && !stop) {
        page++;
        if (page == 2) {
            raise(SIGTERM);
        }
        if (page == 4) {
            raise(SIGINT);
        }
        printf("page %d\n", page);
    }
    if (stop) {
        printf("stopped after page %d\n", page);
    } else {
        printf("finished\n");
    }
    return 0;
}
