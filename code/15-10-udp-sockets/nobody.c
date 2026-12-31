#include <arpa/inet.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

int main(void)
{
    struct sockaddr_in to = {.sin_family = AF_INET, .sin_port = htons(47999)};
    int fd = socket(AF_INET, SOCK_DGRAM, 0);

    if (fd == -1) {
        perror("socket");
        return 1;
    }
    to.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    for (int i = 1; i <= 3; i++) {
        ssize_t sent = sendto(fd, "hello", 5, 0, (struct sockaddr *)&to, sizeof to);

        printf("message %d: %zd bytes sent\n", i, sent);
    }
    close(fd);
    return 0;
}
