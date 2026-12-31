#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { VARIABLES = 20, PEOPLE = 8, NAME = 16 };

struct variable {
    char name[NAME];
    unsigned int users;                         /* one bit for each WHO */
    unsigned int writers;
    bool all_locked;
};

/* The place of the name. A new one is added. -1: no more room. */
static int find_person(char people[][NAME], int *count, const char *name)
{
    for (int i = 0; i < *count; i++) {
        if (strcmp(people[i], name) == 0) {
            return i;
        }
    }
    if (*count == PEOPLE) {
        return -1;
    }
    strcpy(people[*count], name);
    (*count)++;
    return *count - 1;
}

static struct variable *find_variable(struct variable *all, int *count, const char *name)
{
    for (int i = 0; i < *count; i++) {
        if (strcmp(all[i].name, name) == 0) {
            return &all[i];
        }
    }
    if (*count == VARIABLES) {
        return NULL;
    }
    all[*count] = (struct variable){.all_locked = true};
    strcpy(all[*count].name, name);
    (*count)++;
    return &all[*count - 1];
}

static bool one_bit(unsigned int mask)
{
    return mask != 0 && (mask & (mask - 1)) == 0;
}

static const char *verdict(const struct variable *v)
{
    return one_bit(v->users)     ? "private"
           : v->writers == 0     ? "never written"
           : one_bit(v->writers) ? "one writer"
           : v->all_locked       ? "protected"
                                 : "RACE";
}

int main(void)
{
    static struct variable all[VARIABLES];
    char people[PEOPLE][NAME];
    char line[100];
    int variables = 0;
    int persons = 0;
    int number = 0;
    int races = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char who[NAME] = "";
        char how[NAME] = "";
        char name[NAME] = "";
        char lock[NAME] = "";
        char rest[2] = "";
        int parts = sscanf(line, "%15s %15s %15s %15s %1s", who, how, name, lock, rest);
        bool writes = strcmp(how, "write") == 0;
        bool ok = (parts == 3 || (parts == 4 && strcmp(lock, "locked") == 0))
                  && (writes || strcmp(how, "read") == 0);
        int person = ok ? find_person(people, &persons, who) : -1;
        struct variable *v = person >= 0 ? find_variable(all, &variables, name) : NULL;

        number++;
        if (v == NULL) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        v->users |= 1u << person;
        v->writers |= writes ? 1u << person : 0u;
        v->all_locked = v->all_locked && parts == 4;
    }
    for (int i = 0; i < variables; i++) {
        const char *text = verdict(&all[i]);

        printf("%s: %s\n", all[i].name, text);
        races += strcmp(text, "RACE") == 0;
    }
    printf("%d race%s\n", races, races == 1 ? "" : "s");
    return races > 0;
}
