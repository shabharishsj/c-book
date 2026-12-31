#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

/* In the child: number `target` leads to where fd leads. */
static void move_to(int fd, int target)
{
    if (fd == target) {
        return;
    }
    if (dup2(fd, target) == -1) {
        perror("ex5");
        _exit(1);
    }
    close(fd);
}

/* Starts one part. in and out become its input and output.
   spare is an end that only the child has to close, or -1. */
static pid_t start(char *argv[], int in, int out, int spare)
{
    pid_t child = fork();

    if (child != 0) {
        return child;
    }
    if (spare != -1) {
        close(spare);
    }
    move_to(in, STDIN_FILENO);
    move_to(out, STDOUT_FILENO);
    execvp(argv[0], argv);
    fprintf(stderr, "%s: %s\n", argv[0], strerror(errno));
    _exit(127);
}

/* Every colon becomes NULL. false if a part is empty. */
static bool split(int argc, char *argv[])
{
    bool empty = true;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], ":") != 0) {
            empty = false;
        } else if (empty) {
            return false;
        } else {
            argv[i] = NULL;
            empty = true;
        }
    }
    return !empty;
}

int main(int argc, char *argv[])
{
    int in = STDIN_FILENO;
    pid_t last = -1;

    if (!split(argc, argv)) {
        fprintf(stderr, "Usage: ex5 PROGRAM... : PROGRAM...\n");
        return 2;
    }
    for (int i = 1; i < argc; i++) {
        char **part = &argv[i];
        int ends[2] = {-1, STDOUT_FILENO};      /* for the last part */

        while (argv[i] != NULL) {               /* argv[argc] is NULL, too */
            i++;
        }
        if (i < argc && pipe(ends) == -1) {
            perror("ex5");
            return 1;
        }
        last = start(part, in, ends[1], ends[0]);
        if (last == -1) {
            perror("ex5");
            return 1;
        }
        if (in != STDIN_FILENO) {
            close(in);
        }
        if (ends[1] != STDOUT_FILENO) {
            close(ends[1]);
        }
        in = ends[0];
    }

    int status = 0;
    int result = 1;
    pid_t ended = 0;

    while ((ended = wait(&status)) != -1 || errno == EINTR) {
        if (ended == last) {
            result = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
        }
    }
    return result;
}
