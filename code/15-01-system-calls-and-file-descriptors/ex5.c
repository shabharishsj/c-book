#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    bool append = argc == 3 && strcmp(argv[1], "-a") == 0;

    if (argc != 2 && !append) {
        fprintf(stderr, "Usage: ex5 [-a] FILE\n");
        return 2;
    }

    const char *name = argv[argc - 1];
    int fd = open(name, O_WRONLY | O_CREAT | (append ? O_APPEND : O_TRUNC), 0644);

    if (fd == -1) {
        fprintf(stderr, "ex5: %s: %s\n", name, strerror(errno));
        return 1;
    }

    char buffer[4096];
    ssize_t got = 0;
    bool ok = true;

    while (ok && (got = read(STDIN_FILENO, buffer, sizeof buffer)) > 0) {
        ok = write(STDOUT_FILENO, buffer, (size_t)got) == got
             && write(fd, buffer, (size_t)got) == got;
    }
    if (!ok || got == -1) {
        fprintf(stderr, "ex5: not everything was copied\n");
        ok = false;
    }
    if (close(fd) == -1) {
        perror(name);
        ok = false;
    }
    return ok ? 0 : 1;
}
