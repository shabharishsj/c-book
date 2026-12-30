#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* Everything from fd to standard output. false with errno set if not. */
static bool copy(int fd)
{
    char buffer[4096];
    ssize_t got = 0;

    while ((got = read(fd, buffer, sizeof buffer)) > 0) {
        ssize_t written = write(STDOUT_FILENO, buffer, (size_t)got);

        if (written != got) {
            if (written != -1) {
                errno = EIO;            /* only a part: errno is not set then */
            }
            return false;
        }
    }
    return got == 0;
}

static bool copy_file(const char *name)
{
    if (strcmp(name, "-") == 0) {
        return copy(STDIN_FILENO);
    }

    int fd = open(name, O_RDONLY);

    if (fd == -1) {
        return false;
    }

    bool ok = copy(fd);
    int reason = errno;

    close(fd);
    errno = reason;                     /* close may have changed it */
    return ok;
}

int main(int argc, char *argv[])
{
    int result = 0;

    if (argc == 1 && !copy_file("-")) {
        perror("ex4");
        return 1;
    }
    for (int i = 1; i < argc; i++) {
        if (!copy_file(argv[i])) {
            fprintf(stderr, "ex4: %s: %s\n", argv[i], strerror(errno));
            result = 1;
        }
    }
    return result;
}
