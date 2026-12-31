#include "crash.h"
#include "say.h"

struct lamp {
    char name[8];
    volatile uint32_t *port;            /* the register with the lamps */
    uint32_t minutes;
};

static struct lamp lamp = {"lamp", (volatile uint32_t *)0x40028000, 0};

__attribute__((noipa)) static void lamp_name(struct lamp *l, const char *text)
{
    char *to = l->name;

    while ((*to = *text) != '\0') {
        to++;
        text++;
    }
}

__attribute__((noipa)) static void lamp_on(struct lamp *l)
{
    *l->port |= 1;
    l->minutes = 60;
}

__attribute__((noipa)) static void evening(void)
{
    say("evening: lamp on\n");
    lamp_on(&lamp);
    say("done\n");
}

int main(void)
{
    if (crash_report() > 0) {
        return 0;                       /* the end of the experiment */
    }
    evening();
    lamp_name(&lamp, "kitchen lamp");   /* the customer has typed this in */
    evening();
    return 0;
}
