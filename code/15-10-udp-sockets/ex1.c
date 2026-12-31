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
    char buffer[10];

    here.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (in == -1 || out == -1 || bind(in, (struct sockaddr *)&here, size) == -1
        || getsockname(in, (struct sockaddr *)&here, &size) == -1) {
        return 1;
    }
    sendto(out, "abcdef", 6, 0, (struct sockaddr *)&here, size);
    sendto(out, "", 0, 0, (struct sockaddr *)&here, size);
    sendto(out, "xyz", 3, 0, (struct sockaddr *)&here, size);

    printf("%zd\n", recv(in, buffer, 4, 0));
    printf("%zd\n", recv(in, buffer, 4, 0));
    printf("%zd\n", recv(in, buffer, 10, 0));
    printf("%.3s\n", buffer);
    close(in);
    close(out);
    return 0;
}
