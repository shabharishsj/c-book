#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>

static void run(const char *command)
{
    int status = system(command);

    if (status == -1) {
        perror("system");
    } else if (WIFEXITED(status)) {
        printf("exit status %d\n", WEXITSTATUS(status));
    } else {
        printf("ended by a signal\n");
    }
}

int main(void)
{
    printf("counting:\n");
    fflush(stdout);
    run("ls *.c | wc -l");
    run("test -f nothing.txt");
    run("no-such-program 2> /dev/null");
    return 0;
}
