#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool starts_with(const char *text, const char *start)
{
    return strncmp(text, start, strlen(start)) == 0;
}

static bool ends_with(const char *text, const char *end)
{
    size_t length = strlen(text);
    size_t end_length = strlen(end);

    return length >= end_length
        && strcmp(text + length - end_length, end) == 0;
}

static bool is_result(char *argv[], int i)
{
    return strcmp(argv[i - 1], "-o") == 0;
}

static int check_std(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        if (starts_with(argv[i], "-std=")) {
            return 0;
        }
    }
    printf("no -std\n");
    return 1;
}

static int check_order(int argc, char *argv[])
{
    int last = 0;
    int problems = 0;

    for (int i = 1; i < argc; i++) {
        if (!is_result(argv, i)
            && (ends_with(argv[i], ".c") || ends_with(argv[i], ".o"))) {
            last = i;
        }
    }
    for (int i = 1; i < last; i++) {
        if (starts_with(argv[i], "-l")) {
            printf("%s stands before %s\n", argv[i], argv[last]);
            problems++;
        }
    }
    return problems;
}

static int check_result(int argc, char *argv[])
{
    int problems = 0;

    for (int i = 1; i < argc; i++) {
        if (is_result(argv, i)
            && (ends_with(argv[i], ".c") || ends_with(argv[i], ".h"))) {
            printf("the result would overwrite %s\n", argv[i]);
            problems++;
        }
    }
    return problems;
}

static int check_sanitizers(int argc, char *argv[])
{
    bool address = false;
    bool thread = false;

    for (int i = 1; i < argc; i++) {
        if (starts_with(argv[i], "-fsanitize=")) {
            address = address || strstr(argv[i], "address") != NULL;
            thread = thread || strstr(argv[i], "thread") != NULL;
        }
    }
    if (address && thread) {
        printf("address and thread do not go together\n");
        return 1;
    }
    return 0;
}

int main(int argc, char *argv[])
{
    int problems = check_std(argc, argv);

    problems += check_order(argc, argv);
    problems += check_result(argc, argv);
    problems += check_sanitizers(argc, argv);
    if (problems == 0) {
        printf("fine\n");
        return 0;
    }
    return 1;
}
