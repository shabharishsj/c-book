#include <signal.h>
#include <stdio.h>

enum { NEEDED = 3 };

static volatile sig_atomic_t presses = 0;

static void on_interrupt(int signal_number)
{
    signal(signal_number, on_interrupt);        /* for the next time */
    presses++;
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
            if (known >= NEEDED) {
                printf("stopped in round %d\n", round);
                return 0;
            }
            printf("%d more to stop\n", NEEDED - known);
        }
    }
    printf("all rounds done\n");
    return 0;
}
