#include <stdbool.h>
#include <stdio.h>

enum { DEPTH = 100 };

struct stack {
    char items[DEPTH];
    int count;
};

static bool push(struct stack *s, char c)
{
    if (s->count == DEPTH) {
        return false;
    }
    s->items[s->count] = c;
    s->count++;
    return true;
}

static bool pop(struct stack *s, char *c)
{
    if (s->count == 0) {
        return false;
    }
    s->count--;
    *c = s->items[s->count];
    return true;
}

static char partner(char closing)
{
    switch (closing) {
    case ')': return '(';
    case ']': return '[';
    case '}': return '{';
    default:  return '\0';
    }
}

static bool brackets_fit(const char *text)
{
    struct stack open = {.count = 0};

    for (; *text != '\0'; text++) {
        if (*text == '(' || *text == '[' || *text == '{') {
            if (!push(&open, *text)) {
                return false;           /* nested too deeply */
            }
        } else if (partner(*text) != '\0') {
            char last = '\0';

            if (!pop(&open, &last) || last != partner(*text)) {
                return false;
            }
        }
    }
    return open.count == 0;
}

int main(void)
{
    const char *const lines[] = {"{[()()]}", "{[(])}", "{[()]", "a[i] = f(x, {1})", ")("};

    for (int i = 0; i < 5; i++) {
        printf("%-18s %s\n", lines[i], brackets_fit(lines[i]) ? "fits" : "wrong");
    }
    return 0;
}
