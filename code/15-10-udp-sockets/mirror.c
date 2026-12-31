#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>

int main(int argc, char *argv[])
{
    struct sockaddr_in here = {.sin_family = AF_INET};
    int fd = socket(AF_INET, SOCK_DGRAM, 0);

    here.sin_port = htons((uint16_t)(argc == 2 ? atoi(argv[1]) : 0));
    here.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (fd == -1 || bind(fd, (struct sockaddr *)&here, sizeof here) == -1) {
        perror("mirror");
        return 1;
    }
    for (;;) {
        char data[1500];
        struct sockaddr_in from;
        socklen_t from_size = sizeof from;
        ssize_t got = recvfrom(fd, data, sizeof data, 0,
                               (struct sockaddr *)&from, &from_size);

        if (got >= 0) {
            sendto(fd, data, (size_t)got, 0, (struct sockaddr *)&from, from_size);
        }
    }
}
