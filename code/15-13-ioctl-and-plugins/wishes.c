#include <arpa/inet.h>
#include <net/if.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

int main(void)
{
    int ends[2];
    int waiting = 0;

    /* How many bytes are waiting in a pipe? */
    if (pipe(ends) == -1 || write(ends[1], "hello", 5) != 5) {
        return 1;
    }
    if (ioctl(ends[0], FIONREAD, &waiting) == 0) {
        printf("%d bytes are waiting\n", waiting);
    }

    /* Which address does the network card "lo" have? */
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct ifreq wish = {0};

    strcpy(wish.ifr_name, "lo");
    if (fd != -1 && ioctl(fd, SIOCGIFADDR, &wish) == 0) {
        struct sockaddr_in address;

        memcpy(&address, &wish.ifr_addr, sizeof address);
        printf("lo has the address %s\n", inet_ntoa(address.sin_addr));
    }
    return 0;
}
