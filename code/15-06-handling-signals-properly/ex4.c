#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    char *end = NULL;
    long seconds = argc >= 3 ? strtol(argv[1], &end, 10) : 0;
    struct timespec time = {.tv_sec = seconds};
    sigset_t child_only;
    sigset_t old;
    int status = 0;

    if (seconds < 1 || seconds > 60 || *end != '\0') {
        fprintf(stderr, "Usage: ex4 SECONDS PROGRAM...\n");
        return 2;
    }
    sigemptyset(&child_only);
    sigaddset(&child_only, SIGCHLD);
    sigprocmask(SIG_BLOCK, &child_only, &old);

    pid_t child = fork();

    if (child == -1) {
        perror("ex4");
        return 1;
    }
    if (child == 0) {
        sigprocmask(SIG_SETMASK, &old, NULL);
        execvp(argv[2], argv + 2);
        fprintf(stderr, "%s: %s\n", argv[2], strerror(errno));
        _exit(127);
    }

    int number = sigtimedwait(&child_only, NULL, &time);

    if (number == -1) {
        kill(child, SIGTERM);
    }
    if (waitpid(child, &status, 0) == -1) {
        perror("ex4");
        return 1;
    }
    if (number == -1) {
        fprintf(stderr, "too slow\n");
        return 124;
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}
