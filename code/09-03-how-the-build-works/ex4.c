#include <stdio.h>

enum state { STATE_CODE, STATE_LINE, STATE_BLOCK, STATE_STRING, STATE_CHAR };

/* In a string or a character constant: copies, and returns the next state. */
static enum state copy_quoted(int c, enum state state)
{
    int end = state == STATE_STRING ? '"' : '\'';

    putchar(c);
    if (c == '\\') {
        int next = getchar();

        if (next != EOF) {
            putchar(next);
        }
        return state;
    }
    return c == end || c == '\n' ? STATE_CODE : state;
}

static enum state copy_code(int c)
{
    if (c == '/') {
        int next = getchar();

        if (next == '/' || next == '*') {
            putchar(' ');
            return next == '/' ? STATE_LINE : STATE_BLOCK;
        }
        if (next != EOF) {
            ungetc(next, stdin);
        }
    }
    putchar(c);
    return c == '"' ? STATE_STRING : c == '\'' ? STATE_CHAR : STATE_CODE;
}

int main(void)
{
    enum state state = STATE_CODE;
    int previous = 0;           /* only for the end of a block comment */
    int c = getchar();

    while (c != EOF) {
        switch (state) {
        case STATE_CODE:
            state = copy_code(c);
            c = 0;              /* so that the comment does not end with its own star */
            break;
        case STATE_LINE:
            if (c == '\n') {
                putchar(c);
                state = STATE_CODE;
            }
            break;
        case STATE_BLOCK:
            if (previous == '*' && c == '/') {
                state = STATE_CODE;
            }
            break;
        case STATE_STRING:
        case STATE_CHAR:
            state = copy_quoted(c, state);
            break;
        }
        previous = c;
        c = getchar();
    }
    return 0;
}
