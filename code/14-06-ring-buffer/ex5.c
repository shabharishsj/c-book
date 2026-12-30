#include <stdio.h>
#include <string.h>

enum { SIZE = 64 };

struct log_ring {
    char bytes[SIZE];
    unsigned int in;
    unsigned int out;
    int thrown_out;
};

static void throw_out_oldest(struct log_ring *r)
{
    while (r->bytes[r->out % SIZE] != '\n') {
        r->out++;
    }
    r->out++;
    r->thrown_out++;
}

/* The text has no '\n'. */
static void log_put(struct log_ring *r, const char *text)
{
    unsigned int length = (unsigned int)strlen(text);

    if (length > SIZE - 1) {
        length = SIZE - 1;
    }
    while (SIZE - (r->in - r->out) < length + 1) {
        throw_out_oldest(r);
    }
    for (unsigned int i = 0; i < length; i++) {
        r->bytes[r->in % SIZE] = text[i];
        r->in++;
    }
    r->bytes[r->in % SIZE] = '\n';
    r->in++;
}

int main(void)
{
    static struct log_ring ring;
    char line[100] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        log_put(&ring, line);
    }
    printf("%d thrown out\n", ring.thrown_out);
    for (unsigned int i = ring.out; i != ring.in; i++) {
        putchar(ring.bytes[i % SIZE]);
    }
    return 0;
}
