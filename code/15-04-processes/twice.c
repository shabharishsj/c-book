#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    int number = 10;

    printf("before fork: one process\n");
    fflush(stdout);

    pid_t child = fork();

    if (child == -1) {
        perror("fork");
        return 1;
    }
    if (child == 0) {
        number = number + 1;
        printf("child:  number = %d\n", number);
        return 0;
    }
    wait(NULL);                         /* until the child has ended */
    printf("parent: number = %d\n", number);
    return 0;
}
