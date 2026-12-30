#include <signal.h>
#include <stdio.h>
#include <string.h>

static volatile sig_atomic_t end_wanted = 0;
static volatile sig_atomic_t reload_wanted = 0;

static void on_signal(int signal_number)
{
    signal(signal_number, on_signal);           /* for the next time */
    if (signal_number == SIGTERM) {
        end_wanted = 1;
    } else {
        reload_wanted = 1;
    }
}

int main(void)
{
    char command[20] = "";
    int jobs = 0;

    signal(SIGTERM, on_signal);
    signal(SIGINT, on_signal);
    while (scanf("%19s", command) == 1) {
        if (strcmp(command, "work") == 0) {
            jobs++;
            printf("job %d\n", jobs);
        } else if (strcmp(command, "term") == 0) {
            raise(SIGTERM);
            printf("term sent\n");
        } else if (strcmp(command, "reload") == 0) {
            raise(SIGINT);
            printf("reload sent\n");
        }
        if (reload_wanted) {
            reload_wanted = 0;                  /* first delete, then act */
            printf("settings read again\n");
        }
        if (end_wanted) {
            printf("shutting down after %d jobs\n", jobs);
            return 0;
        }
    }
    printf("end of input\n");
    return 0;
}
