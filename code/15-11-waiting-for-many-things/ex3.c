#include <poll.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

static int start(int first, int second)
{
    int ends[2];
    int numbers[2] = {first, second};

    if (pipe(ends) == -1) {
        return -1;
    }
    if (fork() == 0) {
        _exit(write(ends[1], numbers, sizeof numbers) == sizeof numbers ? 0 : 1);
    }
    close(ends[1]);
    return ends[0];
}

int main(void)
{
    struct pollfd fds[2] = {
        {.fd = start(10, 20), .events = POLLIN}, {.fd = start(25, 5), .events = POLLIN}
    };
    int sum = 0;
    int rounds = 0;
    int open_pipes = 2;

    while (rounds < 1000 && open_pipes > 0) {
        rounds++;
        poll(fds, 2, -1);
        for (int i = 0; i < 2; i++) {
            int number = 0;

            if (fds[i].revents & (POLLIN | POLLHUP)) {
                if (read(fds[i].fd, &number, sizeof number) == sizeof number) {
                    sum += number;
                } else {
                    close(fds[i].fd);
                    fds[i].fd = -1;             /* poll ignores it now */
                    open_pipes--;
                }
            }
        }
    }
    while (wait(NULL) > 0) {
        /* no zombies */
    }
    printf("sum %d\n", sum);
    printf("%s\n", rounds < 1000 ? "finished" : "spinning");
    return 0;
}
