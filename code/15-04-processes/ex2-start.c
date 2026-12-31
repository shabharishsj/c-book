#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int run(char *argv[])
{
    /* TODO: fork, execvp, waitpid */
    (void)argv;
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: ex2 PROGRAM...\n");
        return 2;
    }
    printf("exit status %d\n", run(argv + 1));
    return 0;
}
