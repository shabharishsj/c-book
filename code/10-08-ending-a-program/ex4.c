#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>

static bool attempt(long number, const char *command)
{
    fflush(stdout);

    int status = system(command);

    printf("attempt %ld: ", number);
    if (status == -1 || !WIFEXITED(status)) {
        printf("ended by a signal\n");
        return false;
    }
    if (WEXITSTATUS(status) != 0) {
        printf("exit status %d\n", WEXITSTATUS(status));
        return false;
    }
    printf("success\n");
    return true;
}

int main(int argc, char *argv[])
{
    char *end = NULL;
    long attempts = argc == 3 ? strtol(argv[1], &end, 10) : 0;

    if (attempts < 1 || attempts > 10 || *end != '\0') {
        fprintf(stderr, "Usage: ex4 ATTEMPTS COMMAND\n");
        return 2;
    }
    for (long i = 1; i <= attempts; i++) {
        if (attempt(i, argv[2])) {
            return EXIT_SUCCESS;
        }
    }
    printf("gave up\n");
    return EXIT_FAILURE;
}
