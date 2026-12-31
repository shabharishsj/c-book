#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include "net.h"

enum { LINE = 100 };

static int cups = 2;

/* One conversation, until the visitor hangs up. */
static void serve(int visitor)
{
    char line[LINE];
    char answer[LINE];

    while (read_line(visitor, line, sizeof line)) {
        if (strcmp(line, "level?") == 0) {
            snprintf(answer, sizeof answer, "%d cups\n", cups);
        } else if (strcmp(line, "take") == 0 && cups > 0) {
            cups--;
            snprintf(answer, sizeof answer, "enjoy\n");
        } else if (strcmp(line, "take") == 0) {
            snprintf(answer, sizeof answer, "empty\n");
        } else {
            snprintf(answer, sizeof answer, "what?\n");
        }
        if (!send_all(visitor, answer, strlen(answer))) {
            return;
        }
    }
}

int main(int argc, char *argv[])
{
    int port = argc == 2 ? atoi(argv[1]) : 0;
    int door = port >= 1 && port <= 65535 ? tcp_listen((uint16_t)port, false) : -1;

    if (door == -1) {
        perror("coffee");
        return 1;
    }
    for (;;) {
        int visitor = accept(door, NULL, NULL);

        if (visitor == -1) {
            continue;                   /* somebody hung up while waiting */
        }
        serve(visitor);
        close(visitor);
    }
}
