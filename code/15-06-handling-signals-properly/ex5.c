#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum { MOST = 3, STOPPED = -1 };

static pid_t start(char *argv[], const sigset_t *old)
{
    fflush(stdout);

    pid_t child = fork();

    if (child == 0) {
        sigprocmask(SIG_SETMASK, old, NULL);
        execvp(argv[0], argv);
        fprintf(stderr, "%s: %s\n", argv[0], strerror(errno));
        _exit(127);
    }
    return child;
}

/* Waits for the end of the child. Its exit status, or STOPPED. */
static int watch(pid_t child, const sigset_t *wanted)
{
    int number = 0;
    int status = 0;

    while (sigwait(wanted, &number) == 0) {
        if (number == SIGTERM) {
            kill(child, SIGTERM);
            waitpid(child, NULL, 0);
            return STOPPED;
        }
        if (waitpid(child, &status, WNOHANG) == child) {
            break;
        }
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

int main(int argc, char *argv[])
{
    sigset_t wanted;
    sigset_t old;

    if (argc < 2) {
        fprintf(stderr, "Usage: ex5 PROGRAM...\n");
        return 2;
    }
    sigemptyset(&wanted);
    sigaddset(&wanted, SIGCHLD);
    sigaddset(&wanted, SIGTERM);
    sigprocmask(SIG_BLOCK, &wanted, &old);

    for (int failures = 1; ; failures++) {
        pid_t child = start(argv + 1, &old);

        if (child == -1) {
            perror("ex5");
            return 1;
        }

        int result = watch(child, &wanted);

        if (result == STOPPED) {
            printf("stopped\n");
            return 0;
        }
        if (result == 0) {
            printf("finished\n");
            return 0;
        }
        if (failures == MOST) {
            printf("ended with %d, giving up\n", result);
            return 1;
        }
        printf("ended with %d, starting again\n", result);
    }
}
