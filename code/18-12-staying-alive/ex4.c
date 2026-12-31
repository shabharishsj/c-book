#include <stdio.h>
#include <string.h>

enum { CAUSES = 4, WATCHDOG = 2, WINDOW = 60 };

static const char *const names[CAUSES] = {"power", "brownout", "watchdog", "software"};

static int cause_of(const char *name)
{
    for (int i = 0; i < CAUSES; i++) {
        if (strcmp(names[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

int main(void)
{
    int counts[CAUSES] = {0};
    char line[100];
    int number = 0;
    long before = 0;
    long longest = -1;
    long recent[2] = {-1, -1};                  /* the last two by the watchdog */
    long loop = -1;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[12] = "";
        char rest[2] = "";
        long time = 0;
        int cause = -1;

        if (sscanf(line, "%ld %11s %1s", &time, name, rest) == 2) {
            cause = cause_of(name);
        }
        if (cause == -1 || time < before || time > 1000000000) {
            fprintf(stderr, "line %d: wrong\n", number + 1);
            return 2;
        }
        counts[cause]++;
        if (number > 0 && time - before > longest) {
            longest = time - before;
        }
        if (cause != WATCHDOG) {
            recent[0] = recent[1] = -1;
        } else {
            if (loop == -1 && recent[0] != -1 && time - recent[0] <= WINDOW) {
                loop = time;
            }
            recent[0] = recent[1];
            recent[1] = time;
        }
        before = time;
        number++;
    }
    if (number == 0) {
        printf("no starts\n");
        return 0;
    }
    for (int i = 0; i < CAUSES; i++) {
        if (counts[i] > 0) {
            printf("%s %d times\n", names[i], counts[i]);
        }
    }
    if (longest == -1) {
        printf("longest run unknown\n");
    } else {
        printf("longest run %ld s\n", longest);
    }
    if (loop != -1) {
        printf("RESTART LOOP at %ld\n", loop);
        return 1;
    }
    return 0;
}
