#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static int run_into(int fd, char *argv[])
{
    int status = 0;
    pid_t child = fork();

    if (child == -1) {
        return -1;
    }
    if (child == 0) {
        if (dup2(fd, STDOUT_FILENO) == -1) {
            _exit(1);
        }
        close(fd);
        execvp(argv[0], argv);
        fprintf(stderr, "%s: %s\n", argv[0], strerror(errno));
        _exit(127);
    }
    while (waitpid(child, &status, 0) == -1) {
        if (errno != EINTR) {
            return -1;
        }
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

int main(int argc, char *argv[])
{
    if (argc < 3) {
        fprintf(stderr, "Usage: ex4 FILE PROGRAM...\n");
        return 2;
    }

    int fd = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0666);
    struct stat info;

    if (fd == -1) {
        fprintf(stderr, "ex4: %s: %s\n", argv[1], strerror(errno));
        return 1;
    }

    int result = run_into(fd, argv + 2);

    if (result == -1 || fstat(fd, &info) == -1) {
        perror("ex4");
        return 1;
    }
    close(fd);
    printf("exit status %d, %lld bytes in %s\n", result, (long long)info.st_size, argv[1]);
    return 0;
}
