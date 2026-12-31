#include <stdio.h>

enum state { CODE, SLASH, LINE, BLOCK, STAR, TEXT, ESCAPE };

/* A character in the normal program. Prints it, unless it is a slash. */
static enum state in_code(int c, int *quote)
{
    if (c == '/') {
        return SLASH;                           /* perhaps a comment begins */
    }
    putchar(c);
    if (c == '"' || c == '\'') {
        *quote = c;
        return TEXT;
    }
    return CODE;
}

int main(void)
{
    enum state state = CODE;
    int quote = 0;
    int c = 0;

    while ((c = getchar()) != EOF) {
        switch (state) {
        case CODE:
            state = in_code(c, &quote);
            break;
        case SLASH:
            if (c == '/') {
                state = LINE;
            } else if (c == '*') {
                putchar(' ');
                state = BLOCK;
            } else {
                putchar('/');
                state = in_code(c, &quote);
            }
            break;
        case LINE:
            if (c == '\n') {
                putchar(c);
                state = CODE;
            }
            break;
        case BLOCK:
            state = c == '*' ? STAR : BLOCK;
            break;
        case STAR:
            state = c == '/' ? CODE : c == '*' ? STAR : BLOCK;
            break;
        case TEXT:
            putchar(c);
            state = c == '\\' ? ESCAPE : c == quote ? CODE : TEXT;
            break;
        case ESCAPE:
            putchar(c);
            state = TEXT;
            break;
        }
    }
    if (state == SLASH) {
        putchar('/');
    }
    if (state == BLOCK || state == STAR) {
        fprintf(stderr, "comment without an end\n");
        return 1;
    }
    return 0;
}
