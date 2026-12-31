#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    int ends[2];
    char buffer[100];
    ssize_t got = 0;
    long total = 0;

    if (pipe(ends) == -1) {
        return 1;
    }
    if (fork() == 0) {
        _exit(write(ends[1], "hello", 5) == 5 ? 0 : 1);
    }
    while ((got = read(ends[0], buffer, sizeof buffer)) > 0) {
        total += got;
        printf("%ld bytes so far\n", total);
        fflush(stdout);
    }
    printf("finished\n");
    wait(NULL);
    return 0;
}
