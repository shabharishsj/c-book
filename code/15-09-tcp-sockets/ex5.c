#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include "net.h"

enum { LINE = 100, MOST_CUPS = 1000, MOST_FILL = 100, PATIENCE = 10 };

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int cups = 0;                            /* protected by lock */

/* A whole number from 0 to largest, or -1. */
static int parse(const char *text, int largest)
{
    char *end = NULL;
    long n = strtol(text, &end, 10);

    return end != text && *end == '\0' && n >= 0 && n <= largest ? (int)n : -1;
}

/* Must be called with the lock. */
static void answer_to(const char *line, char *answer, size_t size)
{
    int more = strncmp(line, "fill ", 5) == 0 ? parse(line + 5, MOST_FILL) : -1;

    if (strcmp(line, "level?") == 0) {
        snprintf(answer, size, "%d cups\n", cups);
    } else if (strcmp(line, "take") == 0) {
        snprintf(answer, size, "%s\n", cups > 0 ? "enjoy" : "empty");
        cups -= cups > 0;
    } else if (more >= 1 && cups + more > MOST_CUPS) {
        snprintf(answer, size, "full\n");
    } else if (more >= 1) {
        cups += more;
        snprintf(answer, size, "%d cups\n", cups);
    } else {
        snprintf(answer, size, "what?\n");
    }
}

static void *serve(void *argument)
{
    int visitor = (int)(intptr_t)argument;
    char line[LINE];
    char answer[LINE];

    while (read_line(visitor, line, sizeof line)) {
        pthread_mutex_lock(&lock);
        answer_to(line, answer, sizeof answer);
        pthread_mutex_unlock(&lock);
        if (!send_all(visitor, answer, strlen(answer))) {       /* without the lock */
            break;
        }
    }
    close(visitor);
    return NULL;
}

int main(int argc, char *argv[])
{
    int port = argc == 3 ? parse(argv[1], 65535) : -1;

    cups = argc == 3 ? parse(argv[2], MOST_CUPS) : -1;
    if (port < 1 || cups < 0) {
        fprintf(stderr, "Usage: ex5 PORT CUPS\n");
        return 2;
    }

    int door = tcp_listen((uint16_t)port, false);

    if (door == -1) {
        perror("ex5");
        return 1;
    }
    for (;;) {
        struct timeval limit = {.tv_sec = PATIENCE};
        int visitor = accept(door, NULL, NULL);
        pthread_t helper;

        if (visitor == -1) {
            usleep(10000);              /* for example too many open files */
            continue;
        }
        setsockopt(visitor, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit);
        if (pthread_create(&helper, NULL, serve, (void *)(intptr_t)visitor) != 0) {
            close(visitor);
            continue;
        }
        pthread_detach(helper);
    }
}
