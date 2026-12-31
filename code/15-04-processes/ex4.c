#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int run(char *argv[])
{
    int status = 0;

    fflush(stdout);

    pid_t child = fork();

    if (child == -1) {
        perror("fork");
        return -1;
    }
    if (child == 0) {
        execvp(argv[0], argv);
        fprintf(stderr, "%s: %s\n", argv[0], strerror(errno));
        _exit(127);
    }
    while (waitpid(child, &status, 0) == -1) {
        if (errno != EINTR) {
            perror("waitpid");
            return -1;
        }
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

int main(int argc, char *argv[])
{
    char *end = NULL;
    long most = argc >= 3 ? strtol(argv[1], &end, 10) : 0;

    if (most < 1 || most > 10 || *end != '\0') {
        fprintf(stderr, "Usage: ex4 N PROGRAM...\n");
        return 2;
    }
    for (long attempt = 1; attempt <= most; attempt++) {
        int result = run(argv + 2);

        if (result == 0) {
            printf("ok after %ld attempts\n", attempt);
            return 0;
        }
        printf("attempt %ld: exit status %d\n", attempt, result);
    }
    printf("given up\n");
    return 1;
}
