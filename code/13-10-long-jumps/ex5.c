#include <setjmp.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_LINES = 100, WORD = 20 };

struct line {
    char what[WORD];
    char word[WORD];
};

struct mark {
    jmp_buf place;
    struct mark *outer;
};

static struct line script[MAX_LINES];
static int line_count = 0;
static struct mark *innermost = NULL;
static const char *error = "";

static bool is(int line, const char *what)
{
    return strcmp(script[line].what, what) == 0;
}

/* The catch or end that belongs to the block around the line start. */
static int find(int start, const char *what)
{
    int depth = 0;

    for (int i = start; i < line_count; i++) {
        if (depth == 0 && is(i, what)) {
            return i;
        }
        if (is(i, "try")) {
            depth++;
        } else if (is(i, "end")) {
            depth--;
        }
    }
    return line_count;
}

_Noreturn static void fail(const char *word)
{
    struct mark *m = innermost;

    if (m == NULL) {
        printf("uncaught %s\n", word);
        exit(EXIT_FAILURE);
    }
    error = word;
    innermost = m->outer;
    longjmp(m->place, 1);
}

static int run(int line);

/* line is the one with try. Returns the one behind its end. */
static int run_try(const int line)
{
    struct mark m = {.outer = innermost};

    innermost = &m;
    if (setjmp(m.place) == 0) {
        run(line + 1);
        innermost = m.outer;            /* no error: skip the catch part */
    } else {
        printf("caught %s\n", error);
        run(find(line + 1, "catch") + 1);
    }
    return find(line + 1, "end") + 1;
}

/* Runs up to the catch or end of this block, and returns its line. */
static int run(int line)
{
    while (line < line_count && !is(line, "catch") && !is(line, "end")) {
        if (is(line, "try")) {
            line = run_try(line);
            continue;
        }
        if (is(line, "say")) {
            printf("%s\n", script[line].word);
        } else if (is(line, "fail")) {
            fail(script[line].word);
        }
        line++;
    }
    return line;
}

int main(void)
{
    char text[60] = "";

    while (line_count < MAX_LINES && fgets(text, sizeof text, stdin) != NULL) {
        if (sscanf(text, "%19s %19s", script[line_count].what,
                   script[line_count].word) >= 1) {
            line_count++;
        }
    }
    run(0);
    return 0;
}
