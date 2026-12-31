#include <fcntl.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    pid_t child = fork();

    if (child == -1) {
        perror("fork");
        return 1;
    }
    if (child == 0) {
        int fd = open("list.tmp", O_WRONLY | O_CREAT | O_TRUNC, 0666);

        if (fd == -1 || dup2(fd, STDOUT_FILENO) == -1) {
            perror("list.tmp");
            _exit(1);
        }
        close(fd);                              /* descriptor 1 is enough */
        execlp("echo", "echo", "written by echo", (char *)NULL);
        perror("echo");
        _exit(127);
    }
    waitpid(child, NULL, 0);
    printf("echo has ended\n");

    char text[100] = "";
    FILE *file = fopen("list.tmp", "r");

    if (file != NULL && fgets(text, sizeof text, file) != NULL) {
        printf("in the file: %s", text);
    }
    if (file != NULL) {
        fclose(file);
    }
    unlink("list.tmp");
    return 0;
}
