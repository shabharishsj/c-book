#include <stdio.h>
#include <string.h>

#define MAX_NAMES 100
#define MAX_LENGTH 60

struct entry {
    char name[MAX_LENGTH];
    int count;
};

static int find(const struct entry *list, int used, const char *name)
{
    for (int i = 0; i < used; i++) {
        if (strcmp(list[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

/* Counts the name, and hands back how many entries are in use now. */
static int count_name(struct entry *list, int used, const char *name)
{
    int place = find(list, used, name);

    if (place >= 0) {
        list[place].count++;
        return used;
    }
    if (used == MAX_NAMES) {
        return used;
    }
    snprintf(list[used].name, sizeof list[used].name, "%s", name);
    list[used].count = 1;
    return used + 1;
}

int main(void)
{
    static struct entry list[MAX_NAMES];
    char line[1000] = "";
    int used = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char *begin = strstr(line, "[-W");
        char *end = begin == NULL ? NULL : strchr(begin, ']');

        if (end != NULL && end - begin - 1 < MAX_LENGTH) {
            *end = '\0';
            used = count_name(list, used, begin + 1);
        }
    }
    for (int i = 0; i < used; i++) {
        printf("%d %s\n", list[i].count, list[i].name);
    }
    if (used == 0) {
        printf("no warnings\n");
    }
    return 0;
}
