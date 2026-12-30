#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LARGEST = 1000, FAILED = 1, WRONG_USE = 2 };

struct command {
    const char *name;
    const char *help;
    int (*run)(int count, char *texts[]);       /* the exit status */
};

static bool parse_int(const char *text, int low, int high, int *result)
{
    char *end = NULL;

    errno = 0;
    long value = strtol(text, &end, 10);

    if (end == text || *end != '\0' || errno != 0 || value < low || value > high) {
        return false;
    }
    *result = (int)value;
    return true;
}

static bool read_number(const char *text, int *number)
{
    if (!parse_int(text, -LARGEST, LARGEST, number)) {
        fprintf(stderr, "calc: not a number: %s\n", text);
        return false;
    }
    return true;
}

static int usage(void)
{
    fprintf(stderr, "Usage: calc sum|max|help [NUMBER...]\n");
    return WRONG_USE;
}

static int run_sum(int count, char *texts[])
{
    long sum = 0;

    if (count < 1) {
        return usage();
    }
    for (int i = 0; i < count; i++) {
        int number = 0;

        if (!read_number(texts[i], &number)) {
            return FAILED;
        }
        sum += number;
    }
    printf("%ld\n", sum);
    return 0;
}

static int run_max(int count, char *texts[])
{
    int largest = -LARGEST;

    if (count < 1) {
        return usage();
    }
    for (int i = 0; i < count; i++) {
        int number = 0;

        if (!read_number(texts[i], &number)) {
            return FAILED;
        }
        largest = number > largest ? number : largest;
    }
    printf("%d\n", largest);
    return 0;
}

static int run_help(int count, char *texts[]);

static const struct command commands[] = {
    {"sum", "add numbers", run_sum},
    {"max", "find the largest number", run_max},
    {"help", "show this list", run_help}
};

enum { COMMANDS = sizeof commands / sizeof commands[0] };

static int run_help(int count, char *texts[])
{
    (void)count;
    (void)texts;
    for (int i = 0; i < COMMANDS; i++) {
        printf("%-5s %s\n", commands[i].name, commands[i].help);
    }
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        return usage();
    }
    for (int i = 0; i < COMMANDS; i++) {
        if (strcmp(argv[1], commands[i].name) == 0) {
            return commands[i].run(argc - 2, argv + 2);
        }
    }
    return usage();
}
