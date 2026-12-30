#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* In which states can the program be here? Both are possible at once. */
struct states {
    bool closed;
    bool open;
};

struct findings {
    bool leak;
    bool closed_twice;
    bool opened_twice;
};

static void end_of_way(struct states s, struct findings *f)
{
    f->leak = f->leak || s.open;
}

/* Goes on to the closing bracket or to the end, and moves *text there. */
static struct states follow(const char **text, struct states s,
                            struct findings *f)
{
    while (**text != '\0' && **text != ')') {
        char c = **text;

        (*text)++;
        if (c == 'o') {
            f->opened_twice = f->opened_twice || s.open;
            s.open = s.open || s.closed;
            s.closed = false;
        } else if (c == 'c') {
            f->closed_twice = f->closed_twice || s.closed;
            s.closed = s.open || s.closed;
            s.open = false;
        } else if (c == 'r') {
            end_of_way(s, f);
            s = (struct states){false, false};
        } else if (c == '(') {
            struct states inside = follow(text, s, f);

            s.closed = s.closed || inside.closed;
            s.open = s.open || inside.open;
            if (**text == ')') {
                (*text)++;
            }
        }
    }
    return s;
}

int main(void)
{
    char line[200] = "";
    const char *text = line;
    struct findings f = {false, false, false};

    if (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
    }
    end_of_way(follow(&text, (struct states){.closed = true}, &f), &f);
    if (f.leak) {
        printf("leak\n");
    }
    if (f.closed_twice) {
        printf("closed twice\n");
    }
    if (f.opened_twice) {
        printf("opened twice\n");
    }
    if (!f.leak && !f.closed_twice && !f.opened_twice) {
        printf("fine\n");
    }
    return 0;
}
