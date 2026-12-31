#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include "net.h"

enum { LINE = 202 };

static void serve_one(int door)
{
    char line[LINE];
    char answer[30];
    int visitor = accept(door, NULL, NULL);

    while (visitor != -1 && read_line(visitor, line, sizeof line)) {
        snprintf(answer, sizeof answer, "%zu\n", strlen(line));
        if (!send_all(visitor, answer, strlen(answer))) {
            break;
        }
    }
    close(visitor);
}

static bool ask_all(int fd, char *texts[])
{
    char answer[30];

    for (int i = 0; texts[i] != NULL; i++) {
        if (!send_all(fd, texts[i], strlen(texts[i])) || !send_all(fd, "\n", 1)
            || !read_line(fd, answer, sizeof answer)) {
            return false;
        }
        printf("%s: %s\n", texts[i], answer);
    }
    return true;
}

int main(int argc, char *argv[])
{
    bool right = argc >= 2;

    for (int i = 1; i < argc; i++) {
        right = right && strlen(argv[i]) <= LINE - 2;
    }
    if (!right) {
        fprintf(stderr, "Usage: ex4 TEXT...\n");
        return 2;
    }

    int door = tcp_listen(0, false);

    if (door == -1) {
        perror("ex4");
        return 1;
    }

    uint16_t port = tcp_port(door);
    pid_t server = fork();

    if (server == -1) {
        perror("ex4");
        return 1;
    }
    if (server == 0) {
        serve_one(door);
        _exit(0);
    }
    close(door);

    int fd = tcp_connect("127.0.0.1", port);
    bool ok = fd != -1 && ask_all(fd, argv + 1);

    if (!ok) {
        fprintf(stderr, "ex4: no connection\n");
    }
    if (fd != -1) {
        close(fd);
    }
    waitpid(server, NULL, 0);
    return ok ? 0 : 1;
}
