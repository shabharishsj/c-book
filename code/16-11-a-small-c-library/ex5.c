#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 20 };

/* On a real terminal: 13, 8 (or 127) and 21. */
enum { ENTER = '~', BACKSPACE = '<', CTRL_U = '^' };

struct editor {
    char line[MOST + 1];
    int length;
    int previous;
};

/* Takes one character. true if a line is finished. */
static bool take(struct editor *e, int c)
{
    int previous = e->previous;

    e->previous = c;
    if (c == '\n' && previous == ENTER) {
        return false;                   /* the second half of the pair */
    }
    if (c == '\n' || c == ENTER) {
        e->line[e->length] = '\0';
        e->length = 0;
        return true;
    }
    if (c == BACKSPACE) {
        if (e->length > 0) {
            e->length--;
        }
    } else if (c == CTRL_U) {
        e->length = 0;
    } else if (c >= 32 && e->length < MOST) {
        e->line[e->length] = (char)c;
        e->length++;
    }
    return false;
}

static void execute(const char *line, int *target)
{
    int n = 0;
    char rest = 0;

    if (line[0] == '\0') {
        return;
    }
    if (strcmp(line, "get") == 0) {
        printf("target %d\n", *target);
    } else if (sscanf(line, "set %d%c", &n, &rest) == 1 && n >= 5 && n <= 30) {
        *target = n;
        printf("ok\n");
    } else {
        printf("what?\n");
    }
}

int main(void)
{
    struct editor e = {0};
    int target = 21;
    int c = 0;

    while ((c = getchar()) != EOF) {
        if (take(&e, c)) {
            execute(e.line, &target);
        }
    }
    return 0;
}
