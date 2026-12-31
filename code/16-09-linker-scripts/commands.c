#include "say.h"

struct command {
    const char *name;
    void (*run)(void);
};

/* Puts an entry into the table. Any file can do this. */
#define COMMAND(function) \
    __attribute__((section(".commands"), used)) \
    static const struct command function##_entry = {#function, function}

static void status(void)
{
    say("all is well\n");
}
COMMAND(status);

static void version(void)
{
    say("version 1\n");
}
COMMAND(version);

extern const struct command commands_begin[];
extern const struct command commands_end[];

/* Nobody clears these two. After switching on, they contain anything. */
__attribute__((section(".noinit"))) static uint32_t check;
__attribute__((section(".noinit"))) static uint32_t starts;

enum { CHECK = 0x600D };

int main(void)
{
    if (check != CHECK) {               /* just switched on: begin at 0 */
        check = CHECK;
        starts = 0;
    }
    starts++;                           /* after a reset: goes on counting */
    say_number("start number", starts);
    for (const struct command *c = commands_begin; c < commands_end; c++) {
        say(c->name);
        say(": ");
        c->run();
    }
    return 0;
}
