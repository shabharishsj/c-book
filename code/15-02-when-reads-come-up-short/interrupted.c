#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static void on_alarm(int number)
{
    (void)number;                       /* nothing to do, only wake up */
}

int main(void)
{
    struct sigaction action = {.sa_handler = on_alarm};
    char buffer[100];

    sigaction(SIGALRM, &action, NULL);  /* like signal(), see chapter 15-06 */
    alarm(1);                           /* asks for a signal in one second */

    ssize_t got = read(STDIN_FILENO, buffer, sizeof buffer);

    if (got == -1) {
        printf("read: %s, EINTR: %s\n", strerror(errno), errno == EINTR ? "yes" : "no");
    } else {
        printf("%zd bytes\n", got);
    }
    return 0;
}
