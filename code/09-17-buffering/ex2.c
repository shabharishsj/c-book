#include <stdio.h>
#include <stddef.h>

enum { ROOM = 8 };

struct out {
    char buffer[ROOM];
    size_t used;
};

/* This is the expensive call. It must happen as rarely as possible. */
static void deliver(const char *data, size_t size)
{
    printf("[%.*s]", (int)size, data);
}

/* Hands over what is waiting. If nothing is waiting, it does nothing. */
static void out_flush(struct out *o)
{
    if (o->used > 0) {
        deliver(o->buffer, o->used);
        o->used = 0;
    }
}

/* Stores one character. If the buffer is full, everything is handed over. */
static void out_char(struct out *o, char c)
{
    o->buffer[o->used] = c;
    o->used++;
    if (o->used == ROOM) {
        out_flush(o);
    }
}

int main(void)
{
    struct out o = {.used = 0};

    for (const char *p = "The quick brown fox"; *p != '\0'; p++) {
        out_char(&o, *p);
    }
    out_flush(&o);
    out_flush(&o);
    printf("\n");
    return 0;
}
