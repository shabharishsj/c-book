#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { LETTERS = 26, WORD = 10 };

enum type { NONE, INT, UNSIGNED, FLOAT, DOUBLE, CHAR, TYPES };

static const char *const type_names[TYPES] = {
    "none", "int", "unsigned", "float", "double", "char"
};

struct place {
    bool declared;
    enum type effective;
};

static enum type find_type(const char *name)
{
    for (int i = 0; i < TYPES; i++) {
        if (strcmp(type_names[i], name) == 0) {
            return (enum type)i;
        }
    }
    return NONE;
}

/* May memory with this effective type be accessed in this way? */
static bool fits(enum type effective, enum type access)
{
    return access == effective || access == CHAR
        || (effective == INT && access == UNSIGNED)
        || (effective == UNSIGNED && access == INT);
}

static void check(int line, const struct place *p, enum type access)
{
    if (p->effective == NONE) {
        printf("%d: nothing stored\n", line);
    } else if (fits(p->effective, access)) {
        printf("%d: ok\n", line);
    } else {
        printf("%d: not allowed, its type is %s\n", line, type_names[p->effective]);
    }
}

static void do_write(int line, struct place *p, enum type access)
{
    if (p->declared) {
        check(line, p, access);
        return;
    }
    if (access != CHAR) {
        p->effective = access;
    }
    printf("%d: ok\n", line);
}

int main(void)
{
    struct place places[LETTERS] = {{false, NONE}};
    char text[60] = "";
    int line = 0;

    while (fgets(text, sizeof text, stdin) != NULL) {
        char what[WORD] = "";
        char name = 'a';
        char word[WORD] = "";

        line++;
        if (sscanf(text, "%9s %c %9s", what, &name, word) < 2
            || name < 'a' || name > 'z') {
            continue;
        }

        struct place *p = &places[name - 'a'];

        if (strcmp(what, "var") == 0) {
            *p = (struct place){true, find_type(word)};
        } else if (strcmp(what, "heap") == 0) {
            *p = (struct place){false, NONE};
        } else if (strcmp(what, "read") == 0) {
            check(line, p, find_type(word));
        } else if (strcmp(what, "write") == 0) {
            do_write(line, p, find_type(word));
        } else if (strcmp(what, "copy") == 0 && !p->declared
                   && word[0] >= 'a' && word[0] <= 'z') {
            p->effective = places[word[0] - 'a'].effective;
        }
    }
    return 0;
}
