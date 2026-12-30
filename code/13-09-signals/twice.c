#include <signal.h>
#include <stdio.h>

static volatile sig_atomic_t count = 0;

static void on_signal(int signal_number)
{
    (void)signal_number;
    count++;
}

int main(void)
{
    signal(SIGINT, on_signal);
    raise(SIGINT);
    printf("first: %d\n", (int)count);
    fflush(stdout);
    raise(SIGINT);
    printf("second: %d\n", (int)count);
    return 0;
}
