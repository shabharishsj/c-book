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
    char c = 0;

    signal(SIGTERM, on_stop);
    while (!stop && read(STDIN_FILENO, &c, 1) > 0) {
        /* work with c */
    }
    printf("data saved\n");
    return 0;
}
