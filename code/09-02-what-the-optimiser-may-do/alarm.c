#include <signal.h>
#include <stdio.h>
#include <unistd.h>

static int done;

static void ring(int signal_number)
{
    (void)signal_number;
    done = 1;
}

int main(void)
{
    signal(SIGALRM, ring);
    alarm(1);
    while (!done) {
    }
    printf("ring!\n");
    return 0;
}
