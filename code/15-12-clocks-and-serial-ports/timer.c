#include <stdint.h>
#include <stdio.h>
#include <sys/timerfd.h>
#include <unistd.h>

int main(void)
{
    struct itimerspec every = {
        .it_value = {.tv_nsec = 50000000}, .it_interval = {.tv_nsec = 50000000}
    };
    uint64_t passed = 0;
    int fd = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC);

    if (fd == -1 || timerfd_settime(fd, 0, &every, NULL) == -1) {
        perror("timer");
        return 1;
    }
    for (int i = 0; i < 3; i++) {
        if (read(fd, &passed, sizeof passed) != sizeof passed) {
            return 1;
        }
        printf("%d periods\n", (int)passed);
        if (i == 0) {
            usleep(175000);             /* too slow this time */
        }
    }
    close(fd);
    return 0;
}
