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
    long rounds = 0;

    signal(SIGINT, on_stop);            /* Ctrl+C */
    signal(SIGTERM, on_stop);           /* "please end", for example when shutting down */
    printf("working\n");
    fflush(stdout);
    while (!stop && rounds < 2000000000) {
        rounds++;                       /* the work */
    }
    printf("results saved\n");
    return 0;
}
