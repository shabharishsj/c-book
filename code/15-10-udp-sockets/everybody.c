#include <arpa/inet.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

int main(void)
{
    struct sockaddr_in here = {.sin_family = AF_INET};
    socklen_t size = sizeof here;
    int in = socket(AF_INET, SOCK_DGRAM, 0);
    int out = socket(AF_INET, SOCK_DGRAM, 0);
    int yes = 1;
    char text[50];

    here.sin_addr.s_addr = htonl(INADDR_ANY);
    if (in == -1 || out == -1 || bind(in, (struct sockaddr *)&here, size) == -1
        || getsockname(in, (struct sockaddr *)&here, &size) == -1) {
        perror("everybody");
        return 1;
    }
    inet_pton(AF_INET, "127.255.255.255", &here.sin_addr);  /* all in 127.x.x.x */
    if (sendto(out, "x", 1, 0, (struct sockaddr *)&here, size) == -1) {
        perror("without permission");
    }
    setsockopt(out, SOL_SOCKET, SO_BROADCAST, &yes, sizeof yes);
    sendto(out, "who is here?", 12, 0, (struct sockaddr *)&here, size);

    ssize_t got = recv(in, text, sizeof text, 0);

    printf("received: %.*s\n", (int)got, text);
    close(in);
    close(out);
    return 0;
}
