#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { DEPTH = 16 };
enum token_kind { TOKEN_NUMBER, TOKEN_OPERATOR, TOKEN_BAD };

struct token {
    enum token_kind kind;
    union {
        long number;
        char operator;
    };
};

struct stack {
    long values[DEPTH];
    int count;
};

static struct token token_from(const char *word)
{
    if (strlen(word) == 1 && strchr("+-*", word[0]) != NULL) {
        return (struct token){.kind = TOKEN_OPERATOR, .operator = word[0]};
    }

    char *end = NULL;

    errno = 0;

    long number = strtol(word, &end, 10);

    if (end == word || *end != '\0' || errno != 0) {
        return (struct token){.kind = TOKEN_BAD};
    }
    return (struct token){.kind = TOKEN_NUMBER, .number = number};
}

static bool apply(struct stack *s, char operator)
{
    if (s->count < 2) {
        return false;
    }

    long b = s->values[s->count - 1];
    long a = s->values[s->count - 2];
    long result = operator == '+' ? a + b : operator == '-' ? a - b : a * b;

    s->count--;
    s->values[s->count - 1] = result;
    return true;
}

static bool step(struct stack *s, struct token t)
{
    switch (t.kind) {
    case TOKEN_NUMBER:
        if (s->count == DEPTH) {
            return false;
        }
        s->values[s->count] = t.number;
        s->count++;
        return true;
    case TOKEN_OPERATOR:
        return apply(s, t.operator);
    case TOKEN_BAD:
        return false;
    }
    return false;
}

int main(void)
{
    struct stack stack = {0};
    char word[24] = "";

    while (scanf("%23s", word) == 1) {
        if (!step(&stack, token_from(word))) {
            printf("error\n");
            return 1;
        }
    }
    if (stack.count != 1) {
        printf("error\n");
        return 1;
    }
    printf("%ld\n", stack.values[0]);
    return 0;
}
