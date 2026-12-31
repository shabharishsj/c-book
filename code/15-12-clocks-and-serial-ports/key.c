#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

static struct termios before;

static void restore(void)
{
    tcsetattr(STDIN_FILENO, TCSANOW, &before);
}

int main(void)
{
    struct termios t;
    char key = 0;

    if (tcgetattr(STDIN_FILENO, &before) == -1) {
        printf("this is not a terminal\n");
        return 1;
    }
    atexit(restore);                    /* otherwise, the shell stays strange */
    t = before;
    t.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &t);
    printf("Press a key: ");
    fflush(stdout);
    if (read(STDIN_FILENO, &key, 1) == 1) {
        printf("it was number %d\n", key);
    }
    return 0;
}
