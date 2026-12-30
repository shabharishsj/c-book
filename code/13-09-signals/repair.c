#include <signal.h>
#include <stdio.h>

static volatile sig_atomic_t crashes = 0;

static void on_crash(int signal_number)
{
    (void)signal_number;
    crashes++;                          /* noticed! And now go on */
}

int main(void)
{
    int *p = NULL;

    signal(SIGSEGV, on_crash);
    *p = 5;
    printf("still alive\n");
    return 0;
}
