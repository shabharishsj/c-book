#include <signal.h>
#include <stdio.h>
#include <sys/time.h>
#include <unistd.h>

static volatile sig_atomic_t alarms = 0;

static void on_alarm(int number)
{
    (void)number;
    alarms++;
}

int main(void)
{
    struct sigaction action = {.sa_handler = on_alarm};
    struct itimerval every = {{0, 50000}, {0, 50000}};
    sigset_t alarm_only;
    sigset_t old;

    sigemptyset(&action.sa_mask);
    sigaction(SIGALRM, &action, NULL);
    sigemptyset(&alarm_only);
    sigaddset(&alarm_only, SIGALRM);
    sigprocmask(SIG_BLOCK, &alarm_only, &old);
    setitimer(ITIMER_REAL, &every, NULL);
    while (alarms < 3) {
        sigsuspend(&old);
    }
    printf("%d alarms\n", (int)alarms);
    return 0;
}
