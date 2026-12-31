#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

static void report(pid_t child)
{
    int status = 0;

    if (waitpid(child, &status, 0) == -1) {
        perror("waitpid");
    } else if (WIFEXITED(status)) {
        printf("ended with %d\n", WEXITSTATUS(status));
    } else if (WIFSIGNALED(status)) {
        printf("killed by signal %d\n", WTERMSIG(status));
    }
    fflush(stdout);
}

int main(void)
{
    pid_t child = fork();

    if (child == 0) {
        exit(3);
    }
    report(child);

    child = fork();
    if (child == 0) {
        raise(SIGKILL);                 /* kills itself */
    }
    report(child);
    return 0;
}
