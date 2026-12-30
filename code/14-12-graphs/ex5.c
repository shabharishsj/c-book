#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { NAMES = 50, NEEDS = 200 };
enum state { NEW, OPEN, DONE };

struct thing {
    char name[16];
    enum state state;
    int needs[NEEDS];
    int need_count;
};

static struct thing things[NAMES];
static int thing_count = 0;
static int way[NAMES];                  /* the open ones, from the beginning */
static int way_length = 0;
static int order[NAMES];
static int order_length = 0;

/* The number of the name, a new one if necessary, or -1 if there is no room. */
static int number_of(const char *name)
{
    for (int i = 0; i < thing_count; i++) {
        if (strcmp(things[i].name, name) == 0) {
            return i;
        }
    }
    if (thing_count == NAMES || strlen(name) >= sizeof things[0].name) {
        return -1;
    }
    strcpy(things[thing_count].name, name);
    return thing_count++;
}

static void print_circle(int again)
{
    int i = 0;

    while (way[i] != again) {
        i++;
    }
    printf("circle: ");
    for (; i < way_length; i++) {
        printf("%s -> ", things[way[i]].name);
    }
    printf("%s\n", things[again].name);
}

/* false if there is a circle, which is then already printed */
static bool visit(int t)
{
    if (things[t].state == DONE) {
        return true;
    }
    if (things[t].state == OPEN) {
        print_circle(t);
        return false;
    }
    things[t].state = OPEN;
    way[way_length++] = t;
    for (int i = 0; i < things[t].need_count; i++) {
        if (!visit(things[t].needs[i])) {
            return false;
        }
    }
    way_length--;
    things[t].state = DONE;
    order[order_length++] = t;
    return true;
}

static bool read_line(char *line)
{
    const char *name = strtok(line, ": \n");
    int t = name != NULL ? number_of(name) : -1;

    if (name == NULL) {
        return true;                    /* an empty line */
    }
    if (t < 0) {
        return false;
    }
    while ((name = strtok(NULL, ": \n")) != NULL) {
        int need = number_of(name);

        if (need < 0 || things[t].need_count == NEEDS) {
            return false;
        }
        things[t].needs[things[t].need_count++] = need;
    }
    return true;
}

int main(void)
{
    char line[200] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (!read_line(line)) {
            printf("too much\n");
            return 1;
        }
    }
    for (int t = 0; t < thing_count; t++) {
        if (!visit(t)) {
            return 0;
        }
    }
    for (int i = 0; i < order_length; i++) {
        printf("%s\n", things[order[i]].name);
    }
    return 0;
}
