#include <signal.h>
#include <stdio.h>

static volatile sig_atomic_t stop = 0;

static void on_stop(int signal_number)
{
    (void)signal_number;
    stop = 1;
}

int main(void)
{
    signal(SIGTERM, on_stop);
    for (int i = 1; i <= 5 && !stop; i++) {
        if (i == 3) {
            raise(SIGTERM);
        }
        printf("page %d\n", i);
    }
    printf("end\n");
    return 0;
}
