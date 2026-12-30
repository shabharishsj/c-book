#include <signal.h>
#include <stdio.h>

static int total = 40;          /* four values of 10 */
static int count = 4;

static void on_signal(int signal_number)
{
    (void)signal_number;
    printf("average %d\n", total / count);      /* reads globals, and calls printf */
}

int main(void)
{
    signal(SIGINT, on_signal);

    /* add another value of 10 */
    total += 10;
    raise(SIGINT);              /* here, the signal arrives */
    count++;

    printf("average %d\n", total / count);
    return 0;
}
