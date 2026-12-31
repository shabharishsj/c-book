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

    sigemptyset(&action.sa_mask);
    sigaction(SIGALRM, &action, NULL);
    /* TODO: block SIGALRM */
    setitimer(ITIMER_REAL, &every, NULL);
    /* TODO: wait until alarms is 3 */
    printf("%d alarms\n", (int)alarms);
    return 0;
}
