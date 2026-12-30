#include <stdbool.h>
#include <stdio.h>

enum { MAX_CELLS = 100, LETTERS = 26 };

struct piece {
    bool alive;
    int size;
    bool written[MAX_CELLS];
};

/* Allocates. Returns the message for a mistake, or NULL. */
static const char *do_allocate(struct piece *p, int size)
{
    const char *message = p->alive ? "leak" : NULL;

    *p = (struct piece){.alive = true, .size = size};
    return message;
}

static const char *do_free(struct piece *p)
{
    if (!p->alive) {
        return "double free";
    }
    p->alive = false;
    return NULL;
}

static const char *do_access(struct piece *p, int cell, bool write)
{
    if (!p->alive) {
        return "use after free";
    }
    if (cell < 0 || cell >= p->size) {
        return "out of bounds";
    }
    if (write) {
        p->written[cell] = true;
    } else if (!p->written[cell]) {
        return "never written";
    }
    return NULL;
}

int main(void)
{
    static struct piece pieces[LETTERS];
    char line[100] = "";
    int number = 0;
    int mistakes = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char what = ' ';
        char name = 'a';
        int value = 0;
        const char *message = NULL;

        number++;
        if (sscanf(line, "%c %c %d", &what, &name, &value) < 2
            || name < 'a' || name > 'z') {
            continue;
        }

        struct piece *p = &pieces[name - 'a'];

        if (what == 'a' && value <= MAX_CELLS) {
            message = do_allocate(p, value);
        } else if (what == 'f') {
            message = do_free(p);
        } else if (what == 'r' || what == 'w') {
            message = do_access(p, value, what == 'w');
        }
        if (message != NULL) {
            printf("%d: %s\n", number, message);
            mistakes++;
        }
    }
    for (int i = 0; i < LETTERS; i++) {
        if (pieces[i].alive) {
            printf("end: leak of %c\n", 'a' + i);
            mistakes++;
        }
    }
    if (mistakes == 0) {
        printf("0 mistakes\n");
    }
    return 0;
}
