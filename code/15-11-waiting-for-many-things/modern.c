#include <stdio.h>
#include <sys/epoll.h>
#include <unistd.h>

enum { PIPES = 100, EVENTS = 10 };

int main(void)
{
    int ends[PIPES][2];
    struct epoll_event events[EVENTS];
    int watcher = epoll_create1(EPOLL_CLOEXEC);

    if (watcher == -1) {
        perror("epoll");
        return 1;
    }
    for (int i = 0; i < PIPES; i++) {
        struct epoll_event wish = {.events = EPOLLIN, .data.u32 = (unsigned)i};

        if (pipe(ends[i]) == -1
            || epoll_ctl(watcher, EPOLL_CTL_ADD, ends[i][0], &wish) == -1) {
            perror("epoll");
            return 1;
        }
    }
    if (write(ends[7][1], "x", 1) != 1 || write(ends[42][1], "x", 1) != 1) {
        return 1;
    }

    int ready = epoll_wait(watcher, events, EVENTS, 1000);

    for (int i = 0; i < ready; i++) {
        printf("pipe %u is ready\n", events[i].data.u32);
    }
    for (int i = 0; i < PIPES; i++) {
        close(ends[i][0]);
        close(ends[i][1]);
    }
    close(watcher);
    return 0;
}
