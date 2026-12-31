#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    pid_t child = fork();

    if (child == 0) {
        _exit(0);                       /* ends at once */
    }
    sleep(1);                           /* the parent does something else */
    printf("now it is collected\n");
    waitpid(child, NULL, 0);
    fflush(stdout);
    sleep(1);
    return 0;
}
