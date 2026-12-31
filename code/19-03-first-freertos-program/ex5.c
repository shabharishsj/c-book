#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 20, NAME = 16 };

struct task {
    char name[NAME];
    int priority;
    int delay;                          /* ticks that are left */
    bool suspended;
};

static struct task tasks[MOST];
static int count;

static struct task *find(const char *name)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(tasks[i].name, name) == 0) {
            return &tasks[i];
        }
    }
    return NULL;
}

static struct task *running(void)
{
    struct task *best = NULL;

    for (int i = 0; i < count; i++) {
        struct task *t = &tasks[i];

        if (t->delay == 0 && !t->suspended && (best == NULL || t->priority > best->priority)) {
            best = t;
        }
    }
    return best;
}

static bool create(const char *name, int priority)
{
    if (count == MOST || strlen(name) >= NAME || find(name) != NULL || priority < 1
        || priority > 100) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        if (tasks[i].priority == priority) {
            return false;
        }
    }
    snprintf(tasks[count].name, NAME, "%s", name);
    tasks[count].priority = priority;
    count++;
    return true;
}

static bool execute(const char *line)
{
    char word[10] = "";
    char name[20] = "";
    char rest[2] = "";
    int number = 0;
    struct task *t = NULL;

    if (sscanf(line, "create %19s %d %1s", name, &number, rest) == 2) {
        return create(name, number);
    }
    if (sscanf(line, "delay %d %1s", &number, rest) == 1) {
        t = running();
        if (t == NULL || number < 1 || number > 1000) {
            return false;
        }
        t->delay = number;
        return true;
    }
    if (sscanf(line, "%9s %19s %1s", word, name, rest) == 1 && strcmp(word, "tick") == 0) {
        for (int i = 0; i < count; i++) {
            tasks[i].delay -= tasks[i].delay > 0;
        }
        return true;
    }
    t = find(name);
    if (t == NULL || rest[0] != '\0') {
        return false;
    }
    if (strcmp(word, "suspend") == 0) {
        t->suspended = true;
        t->delay = 0;
        return true;
    }
    if (strcmp(word, "resume") == 0) {
        t->suspended = false;
        return true;
    }
    return false;
}

int main(void)
{
    char line[100];

    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        if (!execute(line)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        const struct task *t = running();

        printf("%s\n", t == NULL ? "idle" : t->name);
    }
    return 0;
}
