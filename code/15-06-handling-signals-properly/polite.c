#include <signal.h>
#include <stdio.h>
#include <unistd.h>

static volatile sig_atomic_t stop = 0;

static void on_stop(int number)
{
    (void)number;
    stop = 1;
}

int main(void)
{
    struct sigaction action = {0};
    char c = 0;

    action.sa_handler = on_stop;
    action.sa_flags = 0;                /* no SA_RESTART: read returns with EINTR */
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGTERM, &action, NULL) == -1) {
        perror("sigaction");
        return 1;
    }
    while (!stop && read(STDIN_FILENO, &c, 1) > 0) {
        /* work with c */
    }
    printf("data saved\n");
    return 0;
}
