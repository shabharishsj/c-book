#include "notes.h"
#include "restart.h"
#include "say.h"

/* PLACE, VERSION and WORKS come from the command line. */

int main(void)
{
    say_number("  app: I am version", VERSION);
    if (NOTES(PLACE)->confirmed == 0) {
        say("  app: running as always\n");
        stop();
    }
    if (!WORKS) {
        say("  app: I hang, and the watchdog restarts\n");
        restart();                              /* plays the watchdog */
    }
    say("  app: sensor, network and memory work, confirmed\n");
    flash_write(&NOTES(PLACE)->confirmed, 0);
    restart();                                  /* only to show the next start */
}
