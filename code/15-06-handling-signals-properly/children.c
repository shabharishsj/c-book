#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

static volatile sig_atomic_t collected = 0;

static void on_child(int number)
{
    int saved = errno;                          /* waitpid may change it */

    (void)number;
    while (waitpid(-1, NULL, WNOHANG) > 0) {    /* all that have ended */
        collected++;
    }
    errno = saved;
}

int main(void)
{
    struct sigaction action = {.sa_handler = on_child};
    sigset_t child;
    sigset_t old;

    sigemptyset(&action.sa_mask);
    sigaction(SIGCHLD, &action, NULL);
    sigemptyset(&child);
    sigaddset(&child, SIGCHLD);
    sigprocmask(SIG_BLOCK, &child, &old);

    for (int i = 0; i < 3; i++) {
        if (fork() == 0) {
            _exit(0);
        }
    }
    while (collected < 3) {
        sigsuspend(&old);                       /* sleep until a signal comes */
    }
    sigprocmask(SIG_SETMASK, &old, NULL);
    printf("%d children collected\n", (int)collected);
    return 0;
}
