#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

/* Starts a program. Its descriptor `target` (0 or 1) will lead to
   ends[mine], so to one of the two ends of the pipe. */
static pid_t start(char *const argv[], int ends[2], int mine, int target)
{
    pid_t child = fork();

    if (child != 0) {
        return child;                           /* the parent, or an error */
    }
    if (dup2(ends[mine], target) == -1) {
        perror("dup2");
        _exit(1);
    }
    close(ends[0]);
    close(ends[1]);
    execvp(argv[0], argv);
    perror(argv[0]);
    _exit(127);
}

int main(void)
{
    char *first[] = {"echo", "one two three", NULL};
    char *second[] = {"wc", "-w", NULL};
    int ends[2];

    if (pipe(ends) == -1) {
        perror("pipe");
        return 1;
    }

    pid_t a = start(first, ends, 1, STDOUT_FILENO);
    pid_t b = start(second, ends, 0, STDIN_FILENO);

    close(ends[0]);
    close(ends[1]);                             /* the parent needs neither */
    if (a > 0) {
        waitpid(a, NULL, 0);
    }
    if (b > 0) {
        waitpid(b, NULL, 0);
    }
    return a > 0 && b > 0 ? 0 : 1;
}
