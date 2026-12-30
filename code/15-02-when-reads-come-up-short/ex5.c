#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>

enum { LONGEST = 1000, END = -1 };

struct reader {
    int fd;
    size_t place;               /* the next byte in buffer */
    size_t count;               /* so many are valid */
    unsigned char buffer[4096];
};

/* 0 to 255, or END. An error counts as the end, too. */
static int next_byte(struct reader *r)
{
    while (r->place == r->count) {
        ssize_t got = read(r->fd, r->buffer, sizeof r->buffer);

        if (got == 0 || (got == -1 && errno != EINTR)) {
            return END;
        }
        if (got > 0) {
            r->place = 0;
            r->count = (size_t)got;
        }
    }
    return r->buffer[r->place++];
}

/* c is the first digit. -1 if it is not a permitted length and a colon. */
static int read_length(struct reader *r, int c)
{
    int length = 0;

    if (c < '0' || c > '9') {
        return -1;
    }
    while (c >= '0' && c <= '9') {
        length = length * 10 + (c - '0');
        if (length > LONGEST) {
            return -1;
        }
        c = next_byte(r);
    }
    return c == ':' ? length : -1;
}

static bool print_message(struct reader *r, int first)
{
    char text[LONGEST];
    int length = read_length(r, first);

    if (length == -1) {
        return false;
    }
    for (int i = 0; i < length; i++) {
        int c = next_byte(r);

        if (c == END) {
            return false;
        }
        text[i] = (char)c;
    }
    if (next_byte(r) != ',') {
        return false;
    }
    printf("[%.*s]\n", length, text);
    return true;
}

int main(void)
{
    static struct reader r = {.fd = STDIN_FILENO};
    int c = 0;

    while ((c = next_byte(&r)) != END) {
        if (c != '\n' && !print_message(&r, c)) {
            printf("bad message\n");
            return 1;
        }
    }
    return 0;
}
