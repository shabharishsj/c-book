#include <errno.h>
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include "net.h"

enum { MOST = 50, LINE = 200, NAME = 21, NOBODY = 0 };

struct visitor {
    char name[NAME];
    size_t length;
    char line[LINE + 1];                /* + 1 for the 0 at the end */
};

/* Place 0 is the door. Place i of both arrays belongs together. */
static struct pollfd fds[MOST + 1];
static struct visitor visitors[MOST + 1];
static int count = 1;

static void send_text(int i, const char *text)
{
    send(fds[i].fd, text, strlen(text), MSG_NOSIGNAL | MSG_DONTWAIT);
}

/* To all except one. NOBODY: really to all. */
__attribute__((format(printf, 2, 3)))
static void send_to_others(int except, const char *format, ...)
{
    char text[LINE + 100];
    va_list args;

    va_start(args, format);
    vsnprintf(text, sizeof text, format, args);
    va_end(args);
    for (int i = 1; i < count; i++) {
        if (i != except) {
            send_text(i, text);
        }
    }
}

static void add_visitor(void)
{
    static int numbers = 0;
    int fd = accept(fds[0].fd, NULL, NULL);

    if (fd == -1) {
        return;
    }
    if (count > MOST) {
        close(fd);
        return;
    }
    numbers++;
    fds[count] = (struct pollfd){.fd = fd, .events = POLLIN};
    visitors[count] = (struct visitor){.length = 0};
    snprintf(visitors[count].name, NAME, "guest%d", numbers);
    count++;
    send_to_others(count - 1, "* guest%d has come\n", numbers);
}

static void remove_visitor(int i)
{
    char name[NAME];

    memcpy(name, visitors[i].name, NAME);
    close(fds[i].fd);
    count--;
    fds[i] = fds[count];
    visitors[i] = visitors[count];
    send_to_others(NOBODY, "* %s has left\n", name);
}

static bool name_is_possible(const char *name)
{
    size_t length = strlen(name);

    if (length < 1 || length >= NAME || strchr(name, ' ') != NULL) {
        return false;
    }
    for (int i = 1; i < count; i++) {
        if (strcmp(visitors[i].name, name) == 0) {
            return false;
        }
    }
    return true;
}

static void show_all(int i)
{
    char text[MOST * NAME + 20] = "* here:";
    size_t length = strlen(text);

    for (int k = 1; k < count; k++) {
        length += (size_t)snprintf(text + length, sizeof text - length, " %s",
                                   visitors[k].name);
    }
    snprintf(text + length, sizeof text - length, "\n");
    send_text(i, text);
}

static void execute(int i)
{
    struct visitor *v = &visitors[i];

    if (strcmp(v->line, "/who") == 0) {
        show_all(i);
    } else if (strncmp(v->line, "/name ", 6) == 0) {
        if (!name_is_possible(v->line + 6)) {
            send_text(i, "* not possible\n");
            return;
        }
        send_to_others(i, "* %s is now %s\n", v->name, v->line + 6);
        memcpy(v->name, v->line + 6, strlen(v->line + 6) + 1);  /* it fits: checked */
    } else if (v->line[0] != '\0') {
        send_to_others(i, "%s: %s\n", v->name, v->line);
    }
}

/* false: the visitor has gone, or has sent too long a line. */
static bool read_from(int i)
{
    struct visitor *v = &visitors[i];
    char data[LINE];
    ssize_t got = read(fds[i].fd, data, sizeof data);

    if (got <= 0) {
        return got == -1 && errno == EINTR;
    }
    for (ssize_t k = 0; k < got; k++) {
        if (data[k] == '\n') {
            v->line[v->length] = '\0';
            v->length = 0;
            execute(i);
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
        fprintf(stderr, "Usage: ex5 PORT\n");
        return 2;
    }
    fds[0].events = POLLIN;
    fds[0].fd = tcp_listen((uint16_t)port, false);
    if (fds[0].fd == -1) {
        perror("ex5");
        return 1;
    }
    for (;;) {
        if (poll(fds, (nfds_t)count, -1) == -1) {
            continue;                           /* EINTR */
        }
        for (int i = count - 1; i >= 1; i--) {
            if (fds[i].revents != 0 && !read_from(i)) {
                remove_visitor(i);
            }
        }
        if (fds[0].revents != 0) {
            add_visitor();
        }
    }
}
