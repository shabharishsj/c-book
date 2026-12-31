#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include "net.h"

enum { MOST = 50, LINE = 200 };

struct visitor {
    int number;                 /* for the others */
    size_t length;              /* so much of the line is already there */
    char line[LINE];
};

/* Place 0 is the door. Place i of both arrays belongs together. */
static struct pollfd fds[MOST + 1];
static struct visitor visitors[MOST + 1];
static int count = 1;

static void remove_visitor(int i)
{
    printf("%d has left\n", visitors[i].number);
    close(fds[i].fd);
    count--;
    fds[i] = fds[count];                /* the last one fills the gap */
    visitors[i] = visitors[count];
}

static void add_visitor(void)
{
    static int numbers = 0;
    int fd = accept(fds[0].fd, NULL, NULL);

    if (fd == -1) {
        return;
    }
    if (count > MOST) {
        close(fd);                      /* the room is full */
        return;
    }
    numbers++;
    fds[count] = (struct pollfd){.fd = fd, .events = POLLIN};
    visitors[count] = (struct visitor){.number = numbers};
    count++;
    printf("%d has come\n", numbers);
}

/* Sends the line of visitor i to all others. */
static void tell_others(int i)
{
    char text[LINE + 20];
    int size = snprintf(text, sizeof text, "%d: %.*s\n", visitors[i].number,
                        (int)visitors[i].length, visitors[i].line);

    for (int k = 1; k < count; k++) {
        if (k != i) {
            /* never wait: whoever does not read fast enough misses something */
            send(fds[k].fd, text, (size_t)size, MSG_NOSIGNAL | MSG_DONTWAIT);
        }
    }
}

/* true: the visitor stays. false: has gone, or has sent too long a line. */
static bool read_from(int i)
{
    struct visitor *v = &visitors[i];
    char data[LINE];
    ssize_t got = read(fds[i].fd, data, sizeof data);

    if (got <= 0) {
        return got == -1 && errno == EINTR;     /* only interrupted: stays */
    }
    for (ssize_t k = 0; k < got; k++) {
        if (data[k] == '\n') {
            tell_others(i);
            v->length = 0;
        } else if (v->length == LINE) {
            return false;
        } else {
            v->line[v->length] = data[k];
            v->length++;
        }
    }
    return true;
}

int main(int argc, char *argv[])
{
    int port = argc == 2 ? atoi(argv[1]) : 0;

    if (port < 1 || port > 65535) {
        fprintf(stderr, "Usage: chat PORT\n");
        return 2;
    }
    fds[0].events = POLLIN;
    fds[0].fd = tcp_listen((uint16_t)port, false);
    if (fds[0].fd == -1) {
        perror("chat");
        return 1;
    }
    for (;;) {
        if (poll(fds, (nfds_t)count, -1) == -1 && errno != EINTR) {
            perror("poll");
            return 1;
        }
        for (int i = count - 1; i >= 1; i--) {  /* backwards, because of removing */
            if (fds[i].revents != 0 && !read_from(i)) {
                remove_visitor(i);
            }
        }
        if (fds[0].revents != 0) {
            add_visitor();
        }
        fflush(stdout);
    }
}
