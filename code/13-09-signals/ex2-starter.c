#include <signal.h>
#include <stdio.h>

enum { NEEDED = 3 };

static volatile sig_atomic_t presses = 0;

static void on_interrupt(int signal_number)
{
    /* your code here */
    (void)signal_number;
}

int main(void)
{
    int known = 0;

    signal(SIGINT, on_interrupt);
    for (int round = 1; round <= 10; round++) {
        if (round % 2 == 0) {
            raise(SIGINT);              /* somebody presses Ctrl+C */
        }
        if (presses != known) {
            known = presses;
            /* your code here */
        }
    }
    printf("all rounds done\n");
    return 0;
}
