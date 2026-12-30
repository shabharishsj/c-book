#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct reader {
    const char *at;
    bool ok;
};

static long sum(struct reader *r);

/* Skips spaces and shows the next character. */
static char peek(struct reader *r)
{
    while (isspace((unsigned char)*r->at)) {
        r->at++;
    }
    return *r->at;
}

static long factor(struct reader *r)
{
    char c = peek(r);
    long value = 0;

    if (c == '(') {
        r->at++;
        value = sum(r);
        if (peek(r) == ')') {
            r->at++;
        } else {
            r->ok = false;
        }
    } else if (isdigit((unsigned char)c)) {
        char *end = NULL;

        value = strtol(r->at, &end, 10);
        r->at = end;
    } else {
        r->ok = false;
    }
    return value;
}

static long product(struct reader *r)
{
    long value = factor(r);

    while (r->ok && peek(r) == '*') {
        r->at++;
        value *= factor(r);
    }
    return value;
}

static long sum(struct reader *r)
{
    long value = product(r);

    while (r->ok && (peek(r) == '+' || peek(r) == '-')) {
        char operator = *r->at;

        r->at++;
        if (operator == '+') {
            value += product(r);
        } else {
            value -= product(r);
        }
    }
    return value;
}

int main(void)
{
    char line[202] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        struct reader r = {.at = line, .ok = true};
        long value = sum(&r);

        if (r.ok && peek(&r) == '\0') {
            printf("%ld\n", value);
        } else {
            printf("error\n");
        }
    }
    return 0;
}
