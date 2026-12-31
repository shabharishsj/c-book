#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum { SOURCES = 2 };

/* A child that writes two words, each after a pause. Returns the reading end. */
static int start(const char *word, unsigned int pause_ms)
{
    int ends[2];

    if (pipe(ends) == -1) {
        return -1;
    }
    if (fork() == 0) {
        for (int i = 0; i < 2; i++) {
            usleep(pause_ms * 1000);
            if (write(ends[1], word, strlen(word)) == -1) {
                _exit(1);
            }
        }
        _exit(0);
    }
    close(ends[1]);
    return ends[0];
}

int main(void)
{
    struct pollfd sources[SOURCES] = {
        {.fd = start("fast", 100), .events = POLLIN},
        {.fd = start("slow", 250), .events = POLLIN}
    };
    int open_sources = SOURCES;

    while (open_sources > 0) {
        if (poll(sources, SOURCES, -1) == -1) {
            perror("poll");
            return 1;
        }
        for (int i = 0; i < SOURCES; i++) {
            char text[50];

            if (sources[i].revents == 0) {
                continue;                       /* nothing new here */
            }

            ssize_t got = read(sources[i].fd, text, sizeof text);

            if (got > 0) {
                printf("%d: %.*s\n", i, (int)got, text);
            } else {
                printf("%d: end\n", i);
                close(sources[i].fd);
                sources[i].fd = -1;             /* poll skips it from now on */
                open_sources--;
            }
        }
    }
    while (wait(NULL) > 0) {
        /* until all children have ended */
    }
    return 0;
}
