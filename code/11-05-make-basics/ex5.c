#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_FILES 50
#define MAX_NEEDS 8

struct file {
    char name[40];
    int time;                   /* 0: does not exist */
    bool has_rule;
    int needs[MAX_NEEDS];
    int need_count;
};

static struct file files[MAX_FILES];
static int file_count = 0;
static int build_count = 0;

static int find_or_add(const char *name)
{
    for (int i = 0; i < file_count; i++) {
        if (strcmp(files[i].name, name) == 0) {
            return i;
        }
    }
    if (file_count == MAX_FILES) {
        fprintf(stderr, "too many files\n");
        exit(EXIT_FAILURE);
    }
    snprintf(files[file_count].name, sizeof files[file_count].name, "%s", name);
    file_count++;
    return file_count - 1;
}

/* name: need need ... */
static void read_rule(char *line)
{
    char *colon = strchr(line, ':');

    if (colon == NULL) {
        return;
    }
    *colon = '\0';

    struct file *target = &files[find_or_add(line)];

    target->has_rule = true;
    for (char *word = strtok(colon + 1, " \n");
         word != NULL && target->need_count < MAX_NEEDS;
         word = strtok(NULL, " \n")) {
        target->needs[target->need_count] = find_or_add(word);
        target->need_count++;
    }
}

static void read_all(void)
{
    char line[400] = "";
    bool rules = true;

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (strcmp(line, "---\n") == 0) {
            rules = false;
        } else if (rules) {
            read_rule(line);
        } else {
            char name[40] = "";
            int time = 0;

            if (sscanf(line, "%39s %d", name, &time) == 2) {
                files[find_or_add(name)].time = time;
            }
        }
    }
}

static void update(int index)
{
    struct file *target = &files[index];
    bool build = target->time == 0;

    if (build && !target->has_rule) {
        printf("no rule to make '%s'\n", target->name);
        exit(2);
    }
    for (int i = 0; i < target->need_count; i++) {
        update(target->needs[i]);
        if (files[target->needs[i]].time > target->time) {
            build = true;
        }
    }
    if (build) {
        build_count++;
        target->time = INT_MAX - MAX_FILES + build_count;
        printf("build %s\n", target->name);
    }
}

int main(void)
{
    read_all();
    if (file_count == 0) {
        fprintf(stderr, "no rules\n");
        return 2;
    }
    update(0);
    if (build_count == 0) {
        printf("'%s' is up to date\n", files[0].name);
    }
    return 0;
}
