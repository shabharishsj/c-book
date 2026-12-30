#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

static int *numbers;
static int count = 0;

static void on_stop(int signal_number)
{
    printf("signal %d, %d numbers saved\n", signal_number, count);
    free(numbers);
    exit(0);
}

int main(void)
{
    numbers = malloc(5 * sizeof *numbers);
    if (numbers == NULL) {
        return EXIT_FAILURE;
    }
    signal(SIGTERM, on_stop);
    while (count < 5) {
        numbers[count] = count * count;
        printf("number %d", numbers[count]);
        if (count == 2) {
            raise(SIGTERM);
        }
        printf(" stored\n");
        count++;
    }
    free(numbers);
    return 0;
}
