#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void say(const char *text)
{
    if (write(STDOUT_FILENO, text, strlen(text)) < 0) {
        _exit(2);
    }
}

static void on_abort(int signal_number)
{
    (void)signal_number;
    say("last words\n");
    _exit(1);
}

int main(void)
{
    signal(SIGABRT, on_abort);
    say("working\n");
    abort();
    say("finished\n");
    return 0;
}
