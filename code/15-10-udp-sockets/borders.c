#include <arpa/inet.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

int main(void)
{
    struct sockaddr_in here = {.sin_family = AF_INET};      /* port 0: any */
    socklen_t size = sizeof here;
    int in = socket(AF_INET, SOCK_DGRAM, 0);
    int out = socket(AF_INET, SOCK_DGRAM, 0);
    char buffer[8];

    here.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (in == -1 || out == -1 || bind(in, (struct sockaddr *)&here, size) == -1
        || getsockname(in, (struct sockaddr *)&here, &size) == -1) {
        perror("borders");
        return 1;
    }
    sendto(out, "one", 3, 0, (struct sockaddr *)&here, size);
    sendto(out, "a long message", 14, 0, (struct sockaddr *)&here, size);
    sendto(out, "two", 3, 0, (struct sockaddr *)&here, size);
    for (int i = 0; i < 3; i++) {
        ssize_t got = recv(in, buffer, sizeof buffer, 0);

        printf("%zd: %.*s\n", got, (int)got, buffer);
    }
    close(in);
    close(out);
    return 0;
}
