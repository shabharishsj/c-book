#include <execinfo.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>

/* Runs when the program is already broken: use as little as possible. */
static void on_crash(int signal_number)
{
    static const char message[] = "crash! please send us these lines:\n";
    void *addresses[20];
    int count = backtrace(addresses, 20);

    (void)signal_number;
    write(STDERR_FILENO, message, strlen(message));
    backtrace_symbols_fd(addresses, count, STDERR_FILENO);
    _exit(1);
}

static void store(int *place, int value)
{
    *place = value;
}

int main(void)
{
    void *warm_up[1];

    backtrace(warm_up, 1);              /* loads what it needs, in good time */
    signal(SIGSEGV, on_crash);
    store(NULL, 42);
    return 0;
}
