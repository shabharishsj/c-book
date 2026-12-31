#include <arpa/inet.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>

static void server(int fd)
{
    char question[10];
    struct sockaddr_in from;
    socklen_t size = sizeof from;

    recvfrom(fd, question, sizeof question, 0, NULL, NULL);     /* lost */
    recvfrom(fd, question, sizeof question, 0, (struct sockaddr *)&from, &size);
    sendto(fd, "21 degrees", 10, 0, (struct sockaddr *)&from, size);
}

int main(void)
{
    struct sockaddr_in here = {.sin_family = AF_INET};
    struct timeval limit = {.tv_usec = 100000};
    socklen_t size = sizeof here;
    int door = socket(AF_INET, SOCK_DGRAM, 0);
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    char answer[50];

    here.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (door == -1 || fd == -1 || bind(door, (struct sockaddr *)&here, size) == -1
        || getsockname(door, (struct sockaddr *)&here, &size) == -1) {
        return 1;
    }
    if (fork() == 0) {
        server(door);
        _exit(0);
    }
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit);

    ssize_t got = -1;

    for (int i = 1; i <= 3 && got == -1; i++) {
        sendto(fd, "?", 1, 0, (struct sockaddr *)&here, size);
        got = recv(fd, answer, sizeof answer, 0);
        if (got != -1) {
            printf("attempt %d: %.*s\n", i, (int)got, answer);
        }
    }
    if (got == -1) {
        printf("no answer\n");
    }
    wait(NULL);
    return 0;
}
