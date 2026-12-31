#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

enum { CHILDREN = 3 };

static volatile sig_atomic_t collected = 0;

static void on_child(int number)
{
    int saved = errno;

    (void)number;
    while (waitpid(-1, NULL, WNOHANG) > 0) {
        collected++;
    }
    errno = saved;
}

int main(void)
{
    struct sigaction action = {.sa_handler = on_child};
    sigset_t child;

    sigemptyset(&action.sa_mask);
    sigaction(SIGCHLD, &action, NULL);
    sigemptyset(&child);
    sigaddset(&child, SIGCHLD);
    sigprocmask(SIG_BLOCK, &child, NULL);
    for (int i = 0; i < CHILDREN; i++) {
        pid_t pid = fork();

        if (pid == 0) {
            _exit(0);
        }
        /* waits, but leaves the zombie where it is */
        waitid(P_PID, (id_t)pid, &(siginfo_t){0}, WEXITED | WNOWAIT);
    }
    sigprocmask(SIG_UNBLOCK, &child, NULL);
    printf("%d of %d collected\n", (int)collected, CHILDREN);
    return 0;
}
