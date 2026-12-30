#include <signal.h>
#include <stdio.h>

static volatile sig_atomic_t count = 0;

static void on_signal(int signal_number)
{
    signal(signal_number, on_signal);   /* for the next time */
    count++;
}

int main(void)
{
    signal(SIGINT, on_signal);
    raise(SIGINT);
    raise(SIGINT);
    raise(SIGINT);
    printf("%d\n", (int)count);
    return 0;
}
