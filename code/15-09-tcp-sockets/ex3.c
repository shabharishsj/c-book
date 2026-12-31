#include <stdio.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include "net.h"

static void serve_one(int door)
{
    int visitor = accept(door, NULL, NULL);

    send_all(visitor, "the pot", 7);
    usleep(200000);
    send_all(visitor, " is full\n", 9);
    close(visitor);
}

int main(void)
{
    char answer[100] = "";
    int door = tcp_listen(0, false);
    uint16_t port = tcp_port(door);
    pid_t server = fork();

    if (server == 0) {
        serve_one(door);
        _exit(0);
    }
    close(door);

    int fd = tcp_connect("127.0.0.1", port);

    if (fd == -1 || !read_line(fd, answer, sizeof answer)) {
        printf("no whole answer\n");
        return 1;
    }
    printf("%s\n", answer);
    close(fd);
    waitpid(server, NULL, 0);
    return 0;
}
