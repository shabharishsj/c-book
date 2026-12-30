#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef size_t Source(void *context, char *buffer, size_t size);

struct reader {
    Source *source;
    void *context;
    char buffer[16];
    size_t position;
    size_t filled;
    bool ended;
};

static int reader_char(struct reader *r)
{
    if (r->position == r->filled) {
        if (!r->ended) {
            r->filled = r->source(r->context, r->buffer, sizeof r->buffer);
            r->position = 0;
            r->ended = r->filled == 0;
        }
        if (r->ended) {
            return EOF;
        }
    }
    r->position++;
    return (unsigned char)r->buffer[r->position - 1];
}

/* Like fgets, but without the newline. Too long lines are cut off. */
static bool reader_line(struct reader *r, char *line, size_t size)
{
    size_t used = 0;
    int c = reader_char(r);

    if (c == EOF) {
        return false;
    }
    while (c != EOF && c != '\n') {
        if (used + 1 < size) {
            line[used] = (char)c;
            used++;
        }
        c = reader_char(r);
    }
    line[used] = '\0';
    return true;
}

/* A source for testing: a text, delivered in small pieces. */
struct text_source {
    const char *rest;
    int calls;
};

static size_t text_read(void *context, char *buffer, size_t size)
{
    struct text_source *t = context;
    size_t length = strlen(t->rest);

    if (length > 7) {
        length = 7;
    }
    if (length > size) {
        length = size;
    }
    memcpy(buffer, t->rest, length);
    t->rest += length;
    t->calls++;
    return length;
}

int main(void)
{
    struct text_source text = {.rest = "first line\nsecond, a longer line\n\nlast"};
    struct reader r = {.source = text_read, .context = &text};
    char line[16] = "";

    while (reader_line(&r, line, sizeof line)) {
        printf("[%s]\n", line);
    }
    printf("%d calls\n", text.calls);
    return 0;
}
