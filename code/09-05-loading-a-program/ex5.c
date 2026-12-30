#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { LIBRARIES = 50, NEEDS = 10, NAME = 16 };
enum state { STATE_UNTOUCHED, STATE_IN_PROGRESS, STATE_DONE };

struct library {
    char name[NAME];
    char needs[NEEDS][NAME];
    int need_count;
    enum state state;
};

static struct library libraries[LIBRARIES];
static int count;

static void read_line(char *line)
{
    struct library *l = &libraries[count];
    const char *word = strtok(line, ": \n");

    if (word == NULL || count == LIBRARIES) {
        return;
    }
    snprintf(l->name, sizeof l->name, "%s", word);
    while (l->need_count < NEEDS && (word = strtok(NULL, ": \n")) != NULL) {
        snprintf(l->needs[l->need_count], NAME, "%s", word);
        l->need_count++;
    }
    count++;
}

static struct library *find(const char *name)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(libraries[i].name, name) == 0) {
            return &libraries[i];
        }
    }
    return NULL;
}

/* order collects the names. An error is printed here. */
static bool prepare(const char *name, char *order, size_t size)
{
    struct library *l = find(name);

    if (l == NULL) {
        printf("not found: %s\n", name);
        return false;
    }
    if (l->state == STATE_DONE) {
        return true;
    }
    if (l->state == STATE_IN_PROGRESS) {
        printf("circle at %s\n", name);
        return false;
    }
    l->state = STATE_IN_PROGRESS;
    for (int i = 0; i < l->need_count; i++) {
        if (!prepare(l->needs[i], order, size)) {
            return false;
        }
    }
    l->state = STATE_DONE;

    size_t used = strlen(order);

    snprintf(order + used, size - used, "%s%s", used > 0 ? " " : "", name);
    return true;
}

int main(void)
{
    static char order[LIBRARIES * NAME + 1];
    char line[256] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        read_line(line);
    }
    if (count == 0 || !prepare(libraries[0].name, order, sizeof order)) {
        return 1;
    }
    printf("%s\n", order);
    return 0;
}
