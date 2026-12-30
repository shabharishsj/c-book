#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX = 202 };
enum operation { PUSH, ADD, SUB, MUL };

struct instruction {
    enum operation operation;
    long value;                 /* only for PUSH */
};

struct compiler {
    const char *at;
    bool ok;
    bool folding;
    struct instruction code[MAX];
    size_t count;
};

static void sum(struct compiler *c);

static long calculate(enum operation operation, long a, long b)
{
    switch (operation) {
    case ADD:
        return a + b;
    case SUB:
        return a - b;
    case MUL:
        return a * b;
    case PUSH:
        break;
    }
    return 0;
}

static void emit(struct compiler *c, enum operation operation, long value)
{
    if (c->folding && operation != PUSH && c->count >= 2) {
        struct instruction *a = &c->code[c->count - 2];
        const struct instruction *b = &c->code[c->count - 1];

        if (a->operation == PUSH && b->operation == PUSH) {
            a->value = calculate(operation, a->value, b->value);
            c->count--;
            return;
        }
    }
    if (c->count < MAX) {
        c->code[c->count] = (struct instruction){operation, value};
        c->count++;
    }
}

static char peek(struct compiler *c)
{
    while (isspace((unsigned char)*c->at)) {
        c->at++;
    }
    return *c->at;
}

static void factor(struct compiler *c)
{
    char next = peek(c);

    if (next == '(') {
        c->at++;
        sum(c);
        if (peek(c) == ')') {
            c->at++;
        } else {
            c->ok = false;
        }
    } else if (isdigit((unsigned char)next)) {
        char *end = NULL;

        emit(c, PUSH, strtol(c->at, &end, 10));
        c->at = end;
    } else {
        c->ok = false;
    }
}

static void product(struct compiler *c)
{
    factor(c);
    while (c->ok && peek(c) == '*') {
        c->at++;
        factor(c);
        emit(c, MUL, 0);
    }
}

static void sum(struct compiler *c)
{
    product(c);
    while (c->ok && (peek(c) == '+' || peek(c) == '-')) {
        enum operation operation = *c->at == '+' ? ADD : SUB;

        c->at++;
        product(c);
        emit(c, operation, 0);
    }
}

int main(int argc, char *argv[])
{
    static const char *const names[] = {
        [PUSH] = "push", [ADD] = "add", [SUB] = "sub", [MUL] = "mul"
    };
    char line[MAX] = "";
    struct compiler c = {.at = line, .ok = true};

    c.folding = argc == 2 && strcmp(argv[1], "-O") == 0;
    if (fgets(line, sizeof line, stdin) == NULL) {
        return 1;
    }
    sum(&c);
    if (!c.ok || peek(&c) != '\0') {
        printf("error\n");
        return 1;
    }
    for (size_t i = 0; i < c.count; i++) {
        printf("%s", names[c.code[i].operation]);
        if (c.code[i].operation == PUSH) {
            printf(" %ld", c.code[i].value);
        }
        printf("\n");
    }
    return 0;
}
