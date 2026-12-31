#include <signal.h>
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    sigset_t wanted;
    int number = 0;

    sigemptyset(&wanted);
    sigaddset(&wanted, SIGTERM);
    sigaddset(&wanted, SIGHUP);
    sigaddset(&wanted, SIGUSR1);
    sigprocmask(SIG_BLOCK, &wanted, NULL);      /* they never interrupt */

    while (sigwait(&wanted, &number) == 0 && number != SIGTERM) {
        if (number == SIGHUP) {
            printf("reading the settings again\n");
        } else {
            printf("everything is fine\n");
        }
        fflush(stdout);
    }
    printf("data saved\n");
    return 0;
}
