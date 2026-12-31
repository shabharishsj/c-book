#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    int ends[2];

    if (pipe(ends) == -1) {
        return 1;
    }

    pid_t child = fork();

    if (child == 0) {
        dup2(ends[0], STDIN_FILENO);
        close(ends[0]);
        close(ends[1]);                 /* 1: the child itself has one, too */
        execlp("tr", "tr", "a-z", "A-Z", (char *)NULL);
        _exit(127);
    }
    close(ends[0]);
    if (write(ends[1], "pipe\n", 5) != 5) {
        return 1;
    }
    close(ends[1]);                     /* 2: nothing more will come */
    waitpid(child, NULL, 0);
    return 0;
}
