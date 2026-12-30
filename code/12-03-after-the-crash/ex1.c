#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *volatile doing = "nothing";

static void say(const char *text)
{
    if (write(STDOUT_FILENO, text, strlen(text)) < 0) {
        _exit(2);
    }
}

static void on_abort(int signal_number)
{
    (void)signal_number;
    say("crashed while ");
    say(doing);
    say("\n");
    _exit(1);
}

static void step(const char *name)
{
    doing = name;
    say("working on ");
    say(name);
    say("\n");
}

int main(void)
{
    signal(SIGABRT, on_abort);
    step("reading");
    step("calculating");
    abort();
    step("writing");
    return 0;
}
