#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    int ends[2];

    if (pipe(ends) == -1) {
        perror("pipe");
        return 1;
    }

    pid_t child = fork();

    if (child == -1) {
        perror("fork");
        return 1;
    }
    if (child == 0) {                           /* the child writes */
        const char *text = "hello from the child";
        ssize_t size = (ssize_t)strlen(text);

        close(ends[0]);
        _exit(write(ends[1], text, strlen(text)) == size ? 0 : 1);
    }

    char buffer[100];                           /* the parent reads */
    ssize_t got = 0;
    long total = 0;

    close(ends[1]);                             /* important! */
    while ((got = read(ends[0], buffer, sizeof buffer)) > 0) {
        total += got;
    }
    printf("%ld bytes, finished\n", total);
    close(ends[0]);
    waitpid(child, NULL, 0);
    return 0;
}
