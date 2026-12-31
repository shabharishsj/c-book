#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    fork();
    fork();
    printf("x\n");
    fflush(stdout);
    while (wait(NULL) != -1) {
        /* go on until there are no children left */
    }
    return 0;
}
