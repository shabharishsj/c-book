#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include "net.h"

/* Closes fd, and leaves errno as it was. */
static int give_up(int fd)
{
    int reason = errno;

    close(fd);
    errno = reason;
    return -1;
}

int tcp_listen(uint16_t port, bool open_to_all)
{
    struct sockaddr_in address = {.sin_family = AF_INET};
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    int yes = 1;

    if (fd == -1) {
        return -1;
    }
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(open_to_all ? INADDR_ANY : INADDR_LOOPBACK);
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes) == -1
        || bind(fd, (struct sockaddr *)&address, sizeof address) == -1
        || listen(fd, 10) == -1) {
        return give_up(fd);
    }
    return fd;
}

uint16_t tcp_port(int fd)
{
    struct sockaddr_in address = {0};
    socklen_t size = sizeof address;

    if (getsockname(fd, (struct sockaddr *)&address, &size) == -1) {
        return 0;
    }
    return ntohs(address.sin_port);
}

int tcp_connect(const char *text, uint16_t port)
{
    struct sockaddr_in address = {.sin_family = AF_INET};
    int fd = -1;

    address.sin_port = htons(port);
    if (inet_pton(AF_INET, text, &address.sin_addr) != 1) {
        errno = EINVAL;                 /* not an address */
        return -1;
    }
    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1) {
        return -1;
    }
    if (connect(fd, (struct sockaddr *)&address, sizeof address) == -1) {
        return give_up(fd);
    }
    return fd;
}

bool send_all(int fd, const char *data, size_t size)
{
    size_t done = 0;

    while (done < size) {
        ssize_t sent = send(fd, data + done, size - done, MSG_NOSIGNAL);

        if (sent >= 0) {
            done += (size_t)sent;
        } else if (errno != EINTR) {
            return false;
        }
    }
    return true;
}

bool read_line(int fd, char *line, size_t size)
{
    size_t length = 0;

    for (;;) {
        char c = 0;
        ssize_t got = read(fd, &c, 1);  /* simple, but one call for each byte */

        if (got == -1 && errno == EINTR) {
            continue;
        }
        if (got <= 0) {
            return false;
        }
        if (c == '\n') {
            line[length] = '\0';
            return true;
        }
        if (length + 1 == size) {
            return false;               /* no room left for c and the 0 */
        }
        line[length] = c;
        length++;
    }
}
