#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    for (int i = 1; i <= 3; i++) {
        pid_t child = fork();

        if (child == 0) {
            printf("worker %d\n", i);
            fflush(stdout);
        }
        wait(NULL);
    }
    printf("all done\n");
    return 0;
}
