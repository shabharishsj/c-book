#include <errno.h>
#include <poll.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum { LINE = 500 };

struct stream {
    const char *label;
    size_t length;
    char line[LINE];
};

static void print_line(struct stream *s)
{
    printf("%s: %.*s\n", s->label, (int)s->length, s->line);
    s->length = 0;
}

/* One read. false: this stream has ended. */
static bool read_some(struct stream *s, int fd)
{
    char data[1000];
    ssize_t got = read(fd, data, sizeof data);

    if (got == -1 && errno == EINTR) {
        return true;
    }
    for (ssize_t i = 0; i < got; i++) {
        if (data[i] == '\n') {
            print_line(s);
            continue;
        }
        if (s->length == LINE) {
            print_line(s);
        }
        s->line[s->length] = data[i];
        s->length++;
    }
    if (got <= 0 && s->length > 0) {
        print_line(s);
    }
    fflush(stdout);
    return got > 0;
}

static pid_t start(char *argv[], int out[2], int err[2])
{
    pid_t child = fork();

    if (child != 0) {
        return child;
    }
    dup2(out[1], STDOUT_FILENO);
    dup2(err[1], STDERR_FILENO);
    close(out[0]);
    close(out[1]);
    close(err[0]);
    close(err[1]);
    execvp(argv[0], argv);
    fprintf(stderr, "%s: %s\n", argv[0], strerror(errno));
    _exit(127);
}

int main(int argc, char *argv[])
{
    int out[2];
    int err[2];
    int status = 0;

    if (argc < 2) {
        fprintf(stderr, "Usage: ex4 PROGRAM...\n");
        return 2;
    }
    if (pipe(out) == -1 || pipe(err) == -1) {
        perror("ex4");
        return 1;
    }

    pid_t child = start(argv + 1, out, err);

    close(out[1]);
    close(err[1]);
    if (child == -1) {
        perror("ex4");
        return 1;
    }

    struct pollfd fds[2] = {
        {.fd = out[0], .events = POLLIN}, {.fd = err[0], .events = POLLIN}
    };
    struct stream streams[2] = {{.label = "out"}, {.label = "err"}};
    int open_streams = 2;

    while (open_streams > 0) {
        if (poll(fds, 2, -1) == -1) {
            continue;                           /* EINTR */
        }
        for (int i = 0; i < 2; i++) {
            if (fds[i].revents != 0 && !read_some(&streams[i], fds[i].fd)) {
                close(fds[i].fd);
                fds[i].fd = -1;
                open_streams--;
            }
        }
    }
    waitpid(child, &status, 0);
    printf("exit status %d\n",
           WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status));
    return 0;
}
