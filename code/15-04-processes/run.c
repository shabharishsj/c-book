#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

/* Starts a program, and waits for it. Returns its exit status,
   128 + signal if it was killed, or -1 if fork did not work. */
static int run(char *const argv[])
{
    int status = 0;

    fflush(stdout);

    pid_t child = fork();

    if (child == -1) {
        return -1;
    }
    if (child == 0) {
        execvp(argv[0], argv);
        /* We only get here if it has not worked. */
        fprintf(stderr, "%s: %s\n", argv[0], strerror(errno));
        _exit(127);
    }
    while (waitpid(child, &status, 0) == -1) {
        if (errno != EINTR) {
            return -1;
        }
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

int main(void)
{
    char *echo[] = {"echo", "Hello", "from another program", NULL};
    char *fails[] = {"false", NULL};
    char *wrong[] = {"no-such-program", NULL};

    printf("-> %d\n", run(echo));
    printf("-> %d\n", run(fails));
    printf("-> %d\n", run(wrong));
    return 0;
}
