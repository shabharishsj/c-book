#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 20, NAME = 16 };

static char names[MOST][NAME];
static int count;
static bool before[MOST][MOST];                 /* before[a][b]: a is taken before b */

/* The number of this lock, or -1 if it is too long or one too many. */
static int number_of(const char *name)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(names[i], name) == 0) {
            return i;
        }
    }
    if (count == MOST || strlen(name) >= NAME) {
        return -1;
    }
    snprintf(names[count], NAME, "%s", name);
    count++;
    return count - 1;
}

static bool parse(char *line)
{
    char *word = strtok(line, " \n");
    int last = -1;

    if (word == NULL || strlen(word) >= NAME) {
        return false;
    }
    while ((word = strtok(NULL, " \n")) != NULL) {
        int k = number_of(word);

        if (k < 0) {
            return false;
        }
        if (last >= 0) {
            before[last][k] = true;
        }
        last = k;
    }
    return true;
}

/* The first lock that is not placed and has no open predecessor, or -1. */
static int next_lock(const bool placed[])
{
    for (int k = 0; k < count; k++) {
        bool open = false;

        for (int i = 0; i < count; i++) {
            open = open || (before[i][k] && !placed[i]);
        }
        if (!placed[k] && !open) {
            return k;
        }
    }
    return -1;
}

int main(void)
{
    char line[200];
    bool placed[MOST] = {false};
    int order[MOST];

    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        if (!parse(line)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    for (int i = 0; i < count; i++) {
        order[i] = next_lock(placed);
        if (order[i] < 0) {
            printf("deadlock possible\n");
            return 1;
        }
        placed[order[i]] = true;
    }
    printf("order:");
    for (int i = 0; i < count; i++) {
        printf(" %s", names[order[i]]);
    }
    printf("\n");
    return 0;
}
