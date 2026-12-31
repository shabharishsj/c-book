#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 20, NAME = 17 };                  /* one more than allowed, to notice it */

struct lock {
    char name[NAME];
    char owner[NAME];                           /* empty: free */
    long since;
    int times;
    long longest;
    char by[NAME];
};

static struct lock locks[MOST];
static int count;

/* The lock with this name. If there is none, a new one. NULL: too many. */
static struct lock *find(const char *name)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(locks[i].name, name) == 0) {
            return &locks[i];
        }
    }
    if (count == MOST) {
        return NULL;
    }
    snprintf(locks[count].name, NAME, "%s", name);
    locks[count].longest = -1;
    count++;
    return &locks[count - 1];
}

int main(void)
{
    char line[200];
    long before = 0;

    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        char task[NAME] = "";
        char action[6] = "";
        char name[NAME] = "";
        char rest[2] = "";
        long tick = 0;
        struct lock *k = NULL;

        if (sscanf(line, "%ld %16s %5s %16s %1s", &tick, task, action, name, rest) != 4
            || strlen(task) > 15 || strlen(name) > 15 || tick < before || tick > 1000000000
            || (strcmp(action, "take") != 0 && strcmp(action, "give") != 0)
            || (k = find(name)) == NULL) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        before = tick;

        bool take = action[0] == 't';

        if (!take && k->owner[0] == '\0') {
            fprintf(stderr, "line %d: %s is free\n", number, name);
            return 1;
        }
        if (k->owner[0] != '\0' && (take || strcmp(k->owner, task) != 0)) {
            fprintf(stderr, "line %d: %s belongs to %s\n", number, name, k->owner);
            return 1;
        }
        if (take) {
            snprintf(k->owner, NAME, "%s", task);
            k->since = tick;
            k->times++;
        } else {
            k->owner[0] = '\0';
            if (tick - k->since > k->longest) {
                k->longest = tick - k->since;
                snprintf(k->by, NAME, "%s", task);
            }
        }
    }
    for (int i = 0; i < count; i++) {
        if (locks[i].owner[0] != '\0') {
            fprintf(stderr, "%s still has %s\n", locks[i].owner, locks[i].name);
            return 1;
        }
    }
    for (int i = 0; i < count; i++) {
        printf("%s: %d times, longest %ld by %s\n", locks[i].name, locks[i].times,
               locks[i].longest, locks[i].by);
    }
    return 0;
}
