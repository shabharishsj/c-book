#include <ctype.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

struct reader {
    const char *p;
    bool failed;
    int depth;                  /* open parentheses and signs */
};

static long long expression(struct reader *r);

static char peek(struct reader *r)
{
    while (*r->p == ' ') {
        r->p++;
    }
    return *r->p;
}

/* Everything that does not fit into an int is an error. */
static long long checked(struct reader *r, long long value)
{
    if (value < INT_MIN || value > INT_MAX) {
        r->failed = true;
        return 0;
    }
    return value;
}

static long long factor(struct reader *r)
{
    char c = peek(r);
    long long value = 0;

    if (r->failed || r->depth > 100) {
        r->failed = true;
        return 0;
    }
    r->depth++;
    if (c == '-') {
        r->p++;
        value = checked(r, -factor(r));
    } else if (c == '(') {
        r->p++;
        value = expression(r);
        if (peek(r) == ')') {
            r->p++;
        } else {
            r->failed = true;
        }
    } else if (isdigit((unsigned char)c)) {
        while (isdigit((unsigned char)*r->p)) {
            value = checked(r, value * 10 + (*r->p - '0'));
            r->p++;
        }
    } else {
        r->failed = true;
    }
    r->depth--;
    return value;
}

static long long term(struct reader *r)
{
    long long value = factor(r);

    while (!r->failed && (peek(r) == '*' || peek(r) == '/')) {
        char sign = *r->p;

        r->p++;

        long long right = factor(r);

        if (sign == '*') {
            value = checked(r, value * right);
        } else if (right == 0) {
            r->failed = true;
        } else {
            value = checked(r, value / right);
        }
    }
    return value;
}

static long long expression(struct reader *r)
{
    long long value = term(r);

    while (!r->failed && (peek(r) == '+' || peek(r) == '-')) {
        char sign = *r->p;

        r->p++;

        long long right = term(r);

        value = checked(r, sign == '+' ? value + right : value - right);
    }
    return value;
}

int main(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        struct reader r = {.p = argv[i]};
        long long value = expression(&r);

        if (r.failed || peek(&r) != '\0') {
            printf("error\n");
        } else {
            printf("%lld\n", value);
        }
    }
    return 0;
}
