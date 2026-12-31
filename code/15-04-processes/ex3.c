#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    for (int i = 1; i <= 3; i++) {
        pid_t child = fork();

        if (child == -1) {
            perror("fork");
            return 1;
        }
        if (child == 0) {
            printf("worker %d\n", i);
            fflush(stdout);
            _exit(0);
        }
        waitpid(child, NULL, 0);
    }
    printf("all done\n");
    return 0;
}
