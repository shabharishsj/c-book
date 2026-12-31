#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include "net.h"

int main(void)
{
    const char *page = "<h1>2 cups left</h1>\n";
    char line[1000];
    char head[200];
    int door = tcp_listen(47180, false);

    if (door == -1) {
        perror("web");
        return 1;
    }
    for (;;) {
        int visitor = accept(door, NULL, NULL);

        if (visitor == -1) {
            continue;
        }
        /* read up to the empty line: "\r" alone */
        while (read_line(visitor, line, sizeof line) && strcmp(line, "\r") != 0) {
            /* not interesting for us */
        }
        snprintf(head, sizeof head,
                 "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n"
                 "Content-Length: %zu\r\nConnection: close\r\n\r\n", strlen(page));
        send_all(visitor, head, strlen(head));
        send_all(visitor, page, strlen(page));
        close(visitor);
    }
}
