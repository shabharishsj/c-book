#include <stdio.h>
#include <string.h>

#define MAX_LINES 50
#define MAX_LENGTH 200

struct version {
    char lines[MAX_LINES][MAX_LENGTH];
    int count;
};

/* Reads up to a line with ---, or to the end. */
static void read_version(struct version *v)
{
    char line[MAX_LENGTH] = "";

    v->count = 0;
    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        if (strcmp(line, "---") == 0) {
            return;
        }
        if (v->count < MAX_LINES) {
            strcpy(v->lines[v->count], line);
            v->count++;
        }
    }
}

/* Prints the merged line. Hands back 1 for a conflict, and otherwise 0. */
static int merge_line(const char *base, const char *ours, const char *theirs)
{
    if (strcmp(ours, theirs) == 0 || strcmp(base, theirs) == 0) {
        printf("%s\n", ours);
        return 0;
    }
    if (strcmp(base, ours) == 0) {
        printf("%s\n", theirs);
        return 0;
    }
    printf("<<<<<<< ours\n%s\n=======\n%s\n>>>>>>> theirs\n", ours, theirs);
    return 1;
}

int main(void)
{
    static struct version base;
    static struct version ours;
    static struct version theirs;
    int conflicts = 0;

    read_version(&base);
    read_version(&ours);
    read_version(&theirs);
    if (base.count != ours.count || base.count != theirs.count) {
        fprintf(stderr, "different lengths\n");
        return 101;
    }
    for (int i = 0; i < base.count; i++) {
        conflicts += merge_line(base.lines[i], ours.lines[i], theirs.lines[i]);
    }
    return conflicts;
}
