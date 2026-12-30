#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TARGETS 50
#define MAX_NEEDS 10

enum state { STATE_NEW, STATE_BEGUN, STATE_ENDED };

struct target {
    char name[40];
    int needs[MAX_NEEDS];
    int need_count;
    enum state state;
};

static struct target targets[MAX_TARGETS];
static int target_count = 0;

static int find_or_add(const char *name)
{
    for (int i = 0; i < target_count; i++) {
        if (strcmp(targets[i].name, name) == 0) {
            return i;
        }
    }
    if (target_count == MAX_TARGETS) {
        fprintf(stderr, "too many targets\n");
        exit(EXIT_FAILURE);
    }
    snprintf(targets[target_count].name, sizeof targets[0].name, "%s", name);
    target_count++;
    return target_count - 1;
}

static void read_targets(void)
{
    char line[500] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        const char *word = strtok(line, ": \n");

        if (word == NULL) {
            continue;
        }

        struct target *target = &targets[find_or_add(word)];

        for (word = strtok(NULL, ": \n");
             word != NULL && target->need_count < MAX_NEEDS;
             word = strtok(NULL, ": \n")) {
            target->needs[target->need_count] = find_or_add(word);
            target->need_count++;
        }
    }
}

/* Hands back -1, or the target at which a circle closes. */
static int visit(int index, int *order, int *order_count)
{
    struct target *target = &targets[index];

    if (target->state == STATE_ENDED) {
        return -1;
    }
    if (target->state == STATE_BEGUN) {
        return index;
    }
    target->state = STATE_BEGUN;
    for (int i = 0; i < target->need_count; i++) {
        int circle = visit(target->needs[i], order, order_count);

        if (circle >= 0) {
            return circle;
        }
    }
    target->state = STATE_ENDED;
    order[*order_count] = index;
    (*order_count)++;
    return -1;
}

int main(void)
{
    int order[MAX_TARGETS] = {0};
    int order_count = 0;

    read_targets();
    if (target_count == 0) {
        return 0;
    }

    int circle = visit(0, order, &order_count);

    if (circle >= 0) {
        printf("circle at %s\n", targets[circle].name);
        return 1;
    }
    for (int i = order_count - 1; i >= 0; i--) {
        printf("%s%s", targets[order[i]].name, i > 0 ? " " : "\n");
    }
    return 0;
}
