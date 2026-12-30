#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

static volatile sig_atomic_t received = 0;      /* 0: no signal yet */

static void on_stop(int signal_number)
{
    received = signal_number;
}

int main(void)
{
    int count = 0;
    int *numbers = malloc(5 * sizeof *numbers);

    if (numbers == NULL) {
        return EXIT_FAILURE;
    }
    signal(SIGTERM, on_stop);
    while (count < 5 && received == 0) {
        numbers[count] = count * count;
        printf("number %d", numbers[count]);
        if (count == 2) {
            raise(SIGTERM);
        }
        printf(" stored\n");
        count++;
    }
    if (received != 0) {
        printf("signal %d, %d numbers saved\n", (int)received, count);
    }
    free(numbers);
    return 0;
}
