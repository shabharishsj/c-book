#include <signal.h>
#include <stdio.h>

static volatile sig_atomic_t calls = 0;

static void on_signal(int number)
{
    (void)number;
    calls++;
}

int main(void)
{
    struct sigaction action = {.sa_handler = on_signal};
    sigset_t held;
    sigset_t old;

    sigemptyset(&action.sa_mask);
    sigaction(SIGUSR1, &action, NULL);

    sigemptyset(&held);
    sigaddset(&held, SIGUSR1);
    sigprocmask(SIG_BLOCK, &held, &old);        /* hold back from here ... */
    for (int i = 0; i < 5; i++) {
        raise(SIGUSR1);
    }
    printf("held back: %d calls\n", (int)calls);
    sigprocmask(SIG_SETMASK, &old, NULL);       /* ... to here */
    printf("afterwards: %d calls\n", (int)calls);
    return 0;
}
