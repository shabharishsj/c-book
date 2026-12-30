#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_ENTRIES 200

struct entry {
    char name[64];
    long size;
};

struct list {
    struct entry entries[MAX_ENTRIES];
    int count;
};

/* Reads up to a line with ---, or to the end. */
static void read_list(struct list *list)
{
    char line[200] = "";

    list->count = 0;
    while (fgets(line, sizeof line, stdin) != NULL) {
        struct entry entry = {"", 0};

        if (strcmp(line, "---\n") == 0) {
            return;
        }
        if (sscanf(line, "%63s %ld", entry.name, &entry.size) == 2
            && list->count < MAX_ENTRIES) {
            list->entries[list->count] = entry;
            list->count++;
        }
    }
}

static const struct entry *find(const struct list *list, const char *name)
{
    for (int i = 0; i < list->count; i++) {
        if (strcmp(list->entries[i].name, name) == 0) {
            return &list->entries[i];
        }
    }
    return NULL;
}

int main(void)
{
    static struct list before;
    static struct list after;
    long total = 0;
    bool changed = false;

    read_list(&before);
    read_list(&after);
    for (int i = 0; i < after.count; i++) {
        const struct entry *new_one = &after.entries[i];
        const struct entry *old_one = find(&before, new_one->name);

        if (old_one == NULL) {
            printf("%s new %ld\n", new_one->name, new_one->size);
            total += new_one->size;
            changed = true;
        } else if (old_one->size != new_one->size) {
            printf("%s %+ld\n", new_one->name, new_one->size - old_one->size);
            total += new_one->size - old_one->size;
            changed = true;
        }
    }
    for (int i = 0; i < before.count; i++) {
        const struct entry *old_one = &before.entries[i];

        if (find(&after, old_one->name) == NULL) {
            printf("%s gone %ld\n", old_one->name, old_one->size);
            total -= old_one->size;
            changed = true;
        }
    }
    if (changed) {
        printf("total %+ld\n", total);
    } else {
        printf("no change\n");
    }
    return 0;
}
