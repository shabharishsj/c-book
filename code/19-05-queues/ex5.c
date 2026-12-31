#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 50 };
enum kind { KEY, TEMPERATURE, TEXT };

struct message {
    enum kind kind;
    long time;
    union {
        int key;
        int tenths;
        char text[14];
    } as;
};

static struct message ring[MOST];
static unsigned int in;
static unsigned int out;
static long ready;                              /* when the control is free again */

static bool parse(const char *line, struct message *m)
{
    char word[14] = "";
    char rest[2] = "";
    int n = 0;

    if (sscanf(line, "%ld key %d %1s", &m->time, &n, rest) == 2) {
        m->kind = KEY;
        m->as.key = n;
        return n >= 0 && n <= 99;
    }
    if (sscanf(line, "%ld temp %d %1s", &m->time, &n, rest) == 2) {
        m->kind = TEMPERATURE;
        m->as.tenths = n;
        return n >= -999 && n <= 9999;
    }
    if (sscanf(line, "%ld text %13s %1s", &m->time, word, rest) == 2) {
        m->kind = TEXT;
        snprintf(m->as.text, sizeof m->as.text, "%s", word);
        return strlen(word) <= 12;
    }
    return false;
}

/* Prints the message, and returns how long its processing takes. */
static long process(const struct message *m)
{
    int size = 0;

    switch (m->kind) {
    case KEY:
        printf("key %d\n", m->as.key);
        return 1;
    case TEMPERATURE:
        size = abs(m->as.tenths);
        printf("temperature %s%d.%d\n", m->as.tenths < 0 ? "-" : "", size / 10, size % 10);
        return 2;
    case TEXT:
        printf("text \"%s\"\n", m->as.text);
        return (long)strlen(m->as.text);
    }
    return 0;
}

/* Takes out everything whose turn comes until now. */
static void run_until(long now, unsigned int places)
{
    while (in != out) {
        const struct message *m = &ring[out % places];
        long start = ready > m->time ? ready : m->time;

        if (start > now) {
            return;
        }
        printf("%ld: ", start);
        ready = start + process(m);
        out++;
    }
}

int main(int argc, char *argv[])
{
    char line[100];
    char *end = NULL;
    long places = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    long before = 0;
    int number = 0;
    int lost = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || places < 1 || places > MOST) {
        fprintf(stderr, "Usage: ex5 PLACES\n");
        return 2;
    }

    unsigned int size = (unsigned int)places;

    while (fgets(line, sizeof line, stdin) != NULL) {
        struct message m = {0};

        number++;
        if (!parse(line, &m) || m.time < before || m.time > 1000000000) {
            fflush(stdout);
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        before = m.time;
        run_until(m.time, size);
        if (in - out == size) {
            lost++;
        } else {
            ring[in % size] = m;
            in++;
            run_until(m.time, size);
        }
    }
    run_until(2000000000, size);
    printf("lost %d\n", lost);
    return lost > 0;
}
