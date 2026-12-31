#include <signal.h>
#include <stdio.h>

static volatile sig_atomic_t first = 0;
static volatile sig_atomic_t second = 0;

static void on_signal(int number)
{
    if (number == SIGUSR1) {
        first++;
    } else {
        second++;
    }
}

int main(void)
{
    struct sigaction action = {.sa_handler = on_signal};
    sigset_t held;

    sigemptyset(&action.sa_mask);
    sigaction(SIGUSR1, &action, NULL);
    sigaction(SIGUSR2, &action, NULL);
    sigemptyset(&held);
    sigaddset(&held, SIGUSR1);
    sigaddset(&held, SIGUSR2);
    sigprocmask(SIG_BLOCK, &held, NULL);

    raise(SIGUSR1);
    raise(SIGUSR2);
    raise(SIGUSR1);
    raise(SIGUSR1);
    printf("%d %d\n", (int)first, (int)second);
    sigprocmask(SIG_UNBLOCK, &held, NULL);
    printf("%d %d\n", (int)first, (int)second);
    return 0;
}
