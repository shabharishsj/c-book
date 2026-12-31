#include <arpa/inet.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>

enum { ATTEMPTS = 5 };

/* A bad server: it ignores the first two questions. */
static void bad_server(int fd)
{
    for (int i = 1; i <= 3; i++) {
        char question[20];
        struct sockaddr_in from;
        socklen_t size = sizeof from;

        if (recvfrom(fd, question, sizeof question, 0, (struct sockaddr *)&from, &size) >= 0
            && i == 3) {
            sendto(fd, "12:30", 5, 0, (struct sockaddr *)&from, size);
        }
    }
}

/* Asks up to ATTEMPTS times, and waits twice as long each time. */
static bool ask(int fd, const struct sockaddr_in *server, char answer[20])
{
    int wait_ms = 50;

    for (int i = 1; i <= ATTEMPTS; i++) {
        struct timeval limit = {.tv_sec = wait_ms / 1000,
                                .tv_usec = wait_ms % 1000 * 1000};

        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit);
        sendto(fd, "time?", 5, 0, (const struct sockaddr *)server, sizeof *server);

        ssize_t got = recv(fd, answer, 19, 0);

        if (got >= 0) {
            answer[got] = '\0';
            return true;
        }
        printf("no answer after %d ms\n", wait_ms);
        wait_ms *= 2;
    }
    return false;
}

int main(void)
{
    struct sockaddr_in here = {.sin_family = AF_INET};
    socklen_t size = sizeof here;
    int server = socket(AF_INET, SOCK_DGRAM, 0);
    char answer[20] = "";

    here.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (server == -1 || bind(server, (struct sockaddr *)&here, size) == -1
        || getsockname(server, (struct sockaddr *)&here, &size) == -1) {
        perror("again");
        return 1;
    }
    fflush(stdout);
    if (fork() == 0) {
        bad_server(server);
        _exit(0);
    }
    close(server);

    int fd = socket(AF_INET, SOCK_DGRAM, 0);

    printf("%s\n", fd != -1 && ask(fd, &here, answer) ? answer : "given up");
    close(fd);
    wait(NULL);
    return 0;
}
