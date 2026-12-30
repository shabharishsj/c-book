#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "command.h"

enum { MAP = 1024, POOL = 500, SIZE = 40, RUNS = 3000000 };

struct input {
    char data[SIZE];
    size_t length;
};

static unsigned char hits[MAP];         /* this run: how often at each place */
static unsigned char known[MAP];        /* all runs: which classes were seen */

static struct input pool[POOL];         /* begins with one empty input */
static int pool_count = 1;

static struct input current;
static long run;

/* The compiler inserts a call of this at each branch of command.c. */
void __sanitizer_cov_trace_pc(void)
{
    uintptr_t place = (uintptr_t)__builtin_return_address(0);
    unsigned char *counter = &hits[place / 4 % MAP];

    if (*counter < 255) {
        (*counter)++;
    }
}

/* AddressSanitizer calls this before its report. */
void __asan_on_error(void)
{
    printf("%7ld  \"%.*s\"  CRASH\n", run, (int)current.length, current.data);
    fflush(stdout);
}

/* 1, 2, 3, 4-7, 8-15, 16-31, more: one bit for each class. */
static unsigned char class_of(unsigned char count)
{
    static const unsigned char borders[] = {1, 2, 3, 4, 8, 16, 32};
    unsigned char bit = 0;

    for (size_t i = 0; i < sizeof borders; i++) {
        if (count >= borders[i]) {
            bit = (unsigned char)(1u << i);
        }
    }
    return bit;
}

static bool found_something_new(void)
{
    bool found = false;

    for (int i = 0; i < MAP; i++) {
        unsigned char bit = class_of(hits[i]);

        if ((bit & ~known[i]) != 0) {
            known[i] |= bit;
            found = true;
        }
    }
    return found;
}

static char any_character(void)
{
    return (char)(' ' + rand() % 95);
}

/* Appends, removes or replaces one to three characters. */
static struct input change(struct input in)
{
    for (int n = 1 + rand() % 3; n > 0; n--) {
        if (in.length < SIZE && (in.length == 0 || rand() % 3 == 0)) {
            in.data[in.length] = any_character();
            in.length++;
        } else if (rand() % 6 == 0) {
            in.length--;
        } else {
            in.data[(size_t)rand() % in.length] = any_character();
        }
    }
    return in;
}

/* Pure chance: a new text with 1 to SIZE characters. */
static struct input invent(void)
{
    struct input in = {.length = (size_t)(1 + rand() % SIZE)};

    for (size_t i = 0; i < in.length; i++) {
        in.data[i] = any_character();
    }
    return in;
}

int main(int argc, char *argv[])
{
    bool blind = argc == 2 && strcmp(argv[1], "blind") == 0;

    srand(1);
    for (run = 1; run <= RUNS; run++) {
        char *exact = NULL;

        current = blind ? invent() : change(pool[rand() % pool_count]);
        exact = malloc(current.length + 1);
        if (exact == NULL) {
            return EXIT_FAILURE;
        }
        memcpy(exact, current.data, current.length);
        memset(hits, 0, sizeof hits);
        command_parse(exact, current.length);
        free(exact);

        if (!blind && found_something_new() && pool_count < POOL) {
            pool[pool_count] = current;
            pool_count++;
            printf("%7ld  \"%.*s\"\n", run, (int)current.length, current.data);
            fflush(stdout);
        }
    }
    printf("nothing found\n");
    return 0;
}
