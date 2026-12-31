#include <errno.h>
#include <pty.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

static void show_size(const char *what, int fd)
{
    struct winsize size = {0};

    if (ioctl(fd, TIOCGWINSZ, &size) == -1) {
        printf("%s: %s\n", what, strerror(errno));
        return;
    }
    printf("%s: %d columns, %d rows\n", what, size.ws_col, size.ws_row);
}

int main(void)
{
    struct winsize size = {.ws_row = 25, .ws_col = 80};
    int device = -1;
    int terminal = -1;
    int ends[2];

    if (openpty(&device, &terminal, NULL, NULL, &size) == -1 || pipe(ends) == -1) {
        return 1;
    }
    show_size("terminal", terminal);
    size.ws_col = 132;
    ioctl(device, TIOCSWINSZ, &size);           /* somebody pulls at the window */
    show_size("terminal", terminal);
    show_size("pipe", ends[0]);
    return 0;
}
