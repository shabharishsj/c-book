#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 10 };

struct waiting {
    char name[17];
    unsigned int wanted;
    bool all;
    bool take;
};

static struct waiting list[MOST];
static int count;
static unsigned int bits;

/* Wakes up everybody whose condition is true. */
static void wake(void)
{
    unsigned int taken = 0;
    int left = 0;

    for (int i = 0; i < count; i++) {
        unsigned int found = bits & list[i].wanted;

        if (list[i].all ? found == list[i].wanted : found != 0) {
            printf("%s %02x\n", list[i].name, bits);
            taken |= list[i].take ? list[i].wanted : 0;
        } else {
            list[left] = list[i];               /* close the gap */
            left++;
        }
    }
    count = left;
    bits &= ~taken;
}

static bool begin_waiting(const char *command, const char *name, const char *how, unsigned int n)
{
    struct waiting *w = &list[count];

    if (count == MOST || strlen(name) > 15 || (strcmp(how, "all") != 0 && strcmp(how, "one") != 0)) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        if (strcmp(list[i].name, name) == 0) {
            return false;
        }
    }
    snprintf(w->name, sizeof w->name, "%s", name);
    w->wanted = n;
    w->all = how[0] == 'a';
    w->take = command[0] == 't';
    count++;
    return true;
}

static bool execute(const char *line)
{
    char command[6] = "";
    char name[17] = "";
    char how[4] = "";
    char rest[2] = "";
    unsigned int n = 0;

    if (sscanf(line, "%5s %x %1s", command, &n, rest) == 2 && n >= 1 && n <= 0xff) {
        if (strcmp(command, "set") == 0) {
            bits |= n;
            wake();
            return true;
        }
        if (strcmp(command, "clear") == 0) {
            bits &= ~n;
            return true;
        }
    }
    if (sscanf(line, "%5s %16s %3s %x %1s", command, name, how, &n, rest) != 4 || n < 1 || n > 0xff
        || (strcmp(command, "wait") != 0 && strcmp(command, "take") != 0)
        || !begin_waiting(command, name, how, n)) {
        return false;
    }
    wake();
    return true;
}

int main(void)
{
    char line[100];

    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        if (!execute(line)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    printf("end: bits %02x, waiting:", bits);
    for (int i = 0; i < count; i++) {
        printf(" %s", list[i].name);
    }
    printf("%s\n", count == 0 ? " nobody" : "");
    return 0;
}
