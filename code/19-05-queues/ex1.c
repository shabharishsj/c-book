#include <stdbool.h>
#include <stdio.h>

enum { PLACES = 3 };

static char ring[PLACES];
static unsigned int in;
static unsigned int out;

static bool send(char c)
{
    if (in - out == PLACES) {
        return false;
    }
    ring[in % PLACES] = c;
    in++;
    return true;
}

static bool receive(char *c)
{
    if (in == out) {
        return false;
    }
    *c = ring[out % PLACES];
    out++;
    return true;
}

int main(void)
{
    const char *actions = "ab-cde--f---";      /* a letter: send it. '-': receive */

    for (const char *p = actions; *p != '\0'; p++) {
        char c = '?';

        if (*p != '-') {
            printf("%s %c\n", send(*p) ? "sent" : "lost", *p);
        } else {
            bool ok = receive(&c);

            printf("%s %c\n", ok ? "  got" : "  nothing", c);
        }
    }
    return 0;
}
