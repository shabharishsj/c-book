#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { LEVELS = 20, NAMES = 50, NAME = 32, LINE = 256 };

struct level {
    bool parent_active;
    bool condition;             /* was the #ifdef or #ifndef true? */
    bool active;
};

static struct level levels[LEVELS];
static int depth;
static char names[NAMES][NAME];     /* an empty one is free */

static int find(const char *name)
{
    for (int i = 0; i < NAMES; i++) {
        if (names[i][0] != '\0' && strcmp(names[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

static void define(const char *name)
{
    if (find(name) >= 0) {
        return;
    }
    for (int i = 0; i < NAMES; i++) {
        if (names[i][0] == '\0') {
            snprintf(names[i], NAME, "%s", name);
            return;
        }
    }
}

static bool is_active(void)
{
    return depth == 0 || levels[depth - 1].active;
}

static bool open_level(bool condition)
{
    if (depth == LEVELS) {
        return false;
    }

    bool parent = is_active();

    levels[depth] = (struct level){parent, condition, parent && condition};
    depth++;
    return true;
}

/* Hands back false if the directives do not match. */
static bool process(const char *line)
{
    char word[16] = "";
    char name[NAME] = "";
    int parts = sscanf(line, "#%15s %31s", word, name);

    if (parts < 1) {
        if (is_active()) {
            fputs(line, stdout);
        }
        return true;
    }
    if (strcmp(word, "ifdef") == 0) {
        return open_level(find(name) >= 0);
    }
    if (strcmp(word, "ifndef") == 0) {
        return open_level(find(name) < 0);
    }
    if (strcmp(word, "else") == 0 || strcmp(word, "endif") == 0) {
        if (depth == 0) {
            return false;
        }
        if (word[1] == 'n') {
            depth--;
        } else {
            struct level *top = &levels[depth - 1];

            top->active = top->parent_active && !top->condition;
        }
        return true;
    }
    if (is_active() && parts == 2 && strcmp(word, "define") == 0) {
        define(name);
    } else if (is_active() && parts == 2 && strcmp(word, "undef") == 0) {
        int i = find(name);

        if (i >= 0) {
            names[i][0] = '\0';
        }
    }
    return true;
}

int main(int argc, char *argv[])
{
    char line[LINE] = "";
    bool ok = true;

    for (int i = 1; i < argc; i++) {
        define(argv[i]);
    }
    while (ok && fgets(line, sizeof line, stdin) != NULL) {
        ok = process(line);
    }
    if (!ok || depth != 0) {
        printf("unbalanced\n");
        return 1;
    }
    return 0;
}
