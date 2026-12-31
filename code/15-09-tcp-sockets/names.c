#include <netdb.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

/* Connects to a name or an address, IPv4 or IPv6. -1 for an error. */
static int connect_to(const char *name, const char *port)
{
    struct addrinfo wish = {.ai_family = AF_UNSPEC, .ai_socktype = SOCK_STREAM};
    struct addrinfo *list = NULL;
    int fd = -1;
    int error = getaddrinfo(name, port, &wish, &list);

    if (error != 0) {
        printf("%s: cannot be found\n", name);
        return -1;
    }
    for (struct addrinfo *a = list; a != NULL; a = a->ai_next) {
        fd = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
        if (fd == -1) {
            continue;
        }
        if (connect(fd, a->ai_addr, a->ai_addrlen) == 0) {
            break;                      /* it has worked */
        }
        close(fd);
        fd = -1;
    }
    freeaddrinfo(list);
    return fd;
}

int main(void)
{
    int fd = connect_to("name.invalid", "80");

    if (fd != -1) {
        close(fd);
    }
    printf("descriptor %d\n", fd);
    return 0;
}
