#include <stdio.h>
#include <string.h>

enum level { LEVEL_ERROR, LEVEL_WARN, LEVEL_INFO, LEVEL_DEBUG, LEVELS };

static const char *const names[] = {"ERROR", "WARN", "INFO", "DEBUG"};

_Static_assert(sizeof names / sizeof names[0] == LEVELS, "a name is missing");

/* -1 if there is no such level. */
static int find_level(const char *word)
{
    for (int i = 0; i < LEVELS; i++) {
        if (strcmp(word, names[i]) == 0) {
            return i;
        }
    }
    return -1;
}

int main(int argc, char *argv[])
{
    int limit = argc == 2 ? find_level(argv[1]) : -1;
    int counts[LEVELS] = {0};
    int other = 0;
    char line[500] = "";

    if (limit < 0) {
        fprintf(stderr, "Usage: ex4 LEVEL\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char word[10] = "";
        int level = sscanf(line, "%9s", word) == 1 ? find_level(word) : -1;

        if (level < 0) {
            other++;
            continue;
        }
        counts[level]++;
        if (level <= limit) {
            fputs(line, stdout);
        }
    }
    for (int i = 0; i < LEVELS; i++) {
        printf("%d %s, ", counts[i], names[i]);
    }
    printf("%d other\n", other);
    return counts[LEVEL_ERROR] > 0 ? 1 : 0;
}
