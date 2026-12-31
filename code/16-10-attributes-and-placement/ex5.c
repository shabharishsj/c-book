#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 50, NAME = 31, LINE = 200, RAM_BEGIN = 0x20000000 };

struct function {
    char name[NAME];
    unsigned int address;
    bool visited;
};

static struct function functions[MOST];
static int count;
static bool calls[MOST][MOST];

/* -1 if it is unknown. */
static int find(const char *name)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(functions[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static void visit(int from)
{
    if (functions[from].visited) {
        return;
    }
    functions[from].visited = true;
    for (int to = 0; to < count; to++) {
        if (calls[from][to]) {
            visit(to);
        }
    }
}

/* false for a wrong line. */
static bool take(const char *line)
{
    char first[NAME] = "";
    char second[NAME] = "";
    char rest[2] = "";
    unsigned int address = 0;

    if (sscanf(line, "at %30s %x %1s", first, &address, rest) == 2) {
        if (count == MOST || find(first) != -1) {
            return false;
        }
        strcpy(functions[count].name, first);
        functions[count].address = address;
        count++;
        return true;
    }
    if (sscanf(line, "call %30s %30s %1s", first, second, rest) == 2) {
        int from = find(first);
        int to = find(second);

        if (from == -1 || to == -1) {
            return false;
        }
        calls[from][to] = true;
        return true;
    }
    return false;
}

int main(int argc, char *argv[])
{
    char line[LINE];
    int number = 0;
    bool found = false;

    if (argc != 2) {
        fprintf(stderr, "Usage: ex5 FUNCTION\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        number++;
        if (!take(line)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }

    int start = find(argv[1]);

    if (start == -1) {
        fprintf(stderr, "unknown function\n");
        return 2;
    }
    visit(start);
    for (int i = 0; i < count; i++) {
        if (functions[i].visited && functions[i].address < RAM_BEGIN) {
            printf("%s is in the flash\n", functions[i].name);
            found = true;
        }
    }
    if (!found) {
        printf("ok\n");
    }
    return found ? 1 : 0;
}
