#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { LETTERS = 26, WORD = 10 };

/* What one file says about one name. */
struct marks {
    bool is_normal;
    bool is_static;
    bool is_inline;
    bool is_extern;
    bool is_called;
};

/* What is known about one name in the whole program. */
struct result {
    bool called;
    bool public_needed;
    int public_count;
};

static void end_of_file(struct marks *marks, struct result *results)
{
    for (int i = 0; i < LETTERS; i++) {
        const struct marks *m = &marks[i];
        struct result *r = &results[i];

        if (m->is_normal || (m->is_inline && m->is_extern)) {
            r->public_count++;
        }
        if (m->is_called) {
            r->called = true;
            r->public_needed = r->public_needed || !m->is_static;
        }
        marks[i] = (struct marks){false};
    }
}

int main(void)
{
    struct marks marks[LETTERS] = {{false}};
    struct result results[LETTERS] = {{false}};
    char what[WORD] = "";

    while (scanf("%9s", what) == 1) {
        char name = 'a';

        if (strcmp(what, "file") == 0) {
            end_of_file(marks, results);
            continue;
        }
        if (scanf(" %c", &name) != 1 || name < 'a' || name > 'z') {
            break;
        }

        struct marks *m = &marks[name - 'a'];

        m->is_normal = m->is_normal || strcmp(what, "normal") == 0;
        m->is_static = m->is_static || strcmp(what, "static") == 0;
        m->is_inline = m->is_inline || strcmp(what, "inline") == 0;
        m->is_extern = m->is_extern || strcmp(what, "extern") == 0;
        m->is_called = m->is_called || strcmp(what, "call") == 0;
    }
    end_of_file(marks, results);
    for (int i = 0; i < LETTERS; i++) {
        const struct result *r = &results[i];

        if (!r->called) {
            continue;
        }
        if (r->public_count > 1) {
            printf("%c: %d definitions\n", 'a' + i, r->public_count);
        } else if (r->public_needed && r->public_count == 0) {
            printf("%c: undefined\n", 'a' + i);
        } else {
            printf("%c: ok\n", 'a' + i);
        }
    }
    return 0;
}
