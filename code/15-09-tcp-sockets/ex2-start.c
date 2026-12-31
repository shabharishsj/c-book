#include <ctype.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include "net.h"

static void serve_one(int door)
{
    char line[100];
    int visitor = accept(door, NULL, NULL);

    while (visitor != -1 && read_line(visitor, line, sizeof line)) {
        for (char *p = line; *p != '\0'; p++) {
            *p = (char)toupper((unsigned char)*p);
        }
        send_all(visitor, line, strlen(line));
        send_all(visitor, "\n", 1);
    }
    close(visitor);
}

static bool ask(uint16_t port, const char *text, char *answer, size_t size)
{
    /* TODO */
    (void)port;
    (void)text;
    (void)answer;
    (void)size;
    return false;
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
    if (ask(port, "hello server", answer, sizeof answer)) {
        printf("%s\n", answer);
    } else {
        printf("no answer\n");
        kill(server, SIGKILL);
    }
    waitpid(server, NULL, 0);
    return 0;
}
