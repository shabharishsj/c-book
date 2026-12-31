#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { SIZE = 256, PAGE = 64, MOST = 70, BUSY_FOR = 2 };

struct chip {
    unsigned char memory[SIZE];
    bool may_write;
    int busy;                                   /* so many messages still */
};

/* The number of bytes in the line, or -1. */
static int parse(const char *line, unsigned int *bytes)
{
    int count = 0;

    while (isspace((unsigned char)*line)) {
        line++;
    }
    while (*line != '\0') {
        if (count == MOST || !isxdigit((unsigned char)line[0])
            || !isxdigit((unsigned char)line[1])
            || (line[2] != '\0' && !isspace((unsigned char)line[2]))) {
            return -1;
        }
        sscanf(line, "%2x", &bytes[count]);
        count++;
        line += 2;
        while (isspace((unsigned char)*line)) {
            line++;
        }
    }
    return count > 0 ? count : -1;
}

/* What the chip sends back during byte i of the message. */
static unsigned int answer(const struct chip *c, const unsigned int *bytes, int i)
{
    static const unsigned int id[3] = {0xEF, 0x40, 0x01};

    if (i == 0) {
        return 0xFF;
    }
    if (bytes[0] == 0x05) {
        return (c->busy > 0) | (unsigned)c->may_write << 1;
    }
    if (c->busy > 0) {
        return 0xFF;
    }
    if (bytes[0] == 0x9F && i <= 3) {
        return id[i - 1];
    }
    if (bytes[0] == 0x03 && i >= 2) {
        return c->memory[(bytes[1] + (unsigned)i - 2) % SIZE];
    }
    return 0xFF;
}

/* CS rises: now the command takes effect. */
static void finish(struct chip *c, const unsigned int *bytes, int count)
{
    bool ignored = c->busy > 0;
    unsigned int address = count > 1 ? bytes[1] : 0;
    unsigned int page = address / PAGE * PAGE;

    if (c->busy > 0) {
        c->busy--;
    }
    if (ignored) {
        return;
    }
    if (bytes[0] == 0x06) {
        c->may_write = true;
    } else if (bytes[0] == 0x02 && count >= 3 && c->may_write) {
        for (int i = 2; i < count; i++) {
            c->memory[page + (address + (unsigned)i - 2) % PAGE] &= (unsigned char)bytes[i];
        }
        c->may_write = false;
        c->busy = BUSY_FOR;
    } else if (bytes[0] == 0x20 && count >= 2 && c->may_write) {
        memset(c->memory + page, 0xFF, PAGE);
        c->may_write = false;
        c->busy = BUSY_FOR;
    }
}

int main(void)
{
    struct chip c = {0};
    char line[400];
    int number = 0;

    memset(c.memory, 0xFF, sizeof c.memory);
    while (fgets(line, sizeof line, stdin) != NULL) {
        unsigned int bytes[MOST];
        int count = parse(line, bytes);

        number++;
        if (count == -1) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        for (int i = 0; i < count; i++) {
            printf("%s%02X", i == 0 ? "" : " ", answer(&c, bytes, i));
        }
        printf("\n");
        finish(&c, bytes, count);
    }
    return 0;
}
