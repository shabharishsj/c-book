#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_ENTRIES 100
#define TEXT_SIZE 200

struct entry {
    char text[TEXT_SIZE];
    int count;
};

/* Builds NAME ERROR "TEXT". false if this request has not failed. */
static bool describe(const char *line, char out[TEXT_SIZE])
{
    char name[40] = "";
    char error[40] = "";
    char argument[100] = "";
    const char *failure = strstr(line, "= -1 ");
    const char *quote = strchr(line, '"');

    if (failure == NULL || sscanf(line, "%39[^(]", name) != 1
        || sscanf(failure, "= -1 %39s", error) != 1) {
        return false;
    }
    if (quote != NULL && quote < failure
        && sscanf(quote, "\"%99[^\"]", argument) == 1) {
        snprintf(out, TEXT_SIZE, "%s %s \"%s\"", name, error, argument);
    } else {
        snprintf(out, TEXT_SIZE, "%s %s", name, error);
    }
    return true;
}

/* Hands back how many entries are in use now. */
static int count_text(struct entry *list, int used, const char *text)
{
    for (int i = 0; i < used; i++) {
        if (strcmp(list[i].text, text) == 0) {
            list[i].count++;
            return used;
        }
    }
    if (used < MAX_ENTRIES) {
        strcpy(list[used].text, text);
        list[used].count = 1;
        used++;
    }
    return used;
}

int main(void)
{
    static struct entry list[MAX_ENTRIES];
    char line[2000] = "";
    char text[TEXT_SIZE] = "";
    int used = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (describe(line, text)) {
            used = count_text(list, used, text);
        }
    }
    for (int i = 0; i < used; i++) {
        printf("%d %s\n", list[i].count, list[i].text);
    }
    if (used == 0) {
        printf("no failures\n");
    }
    return 0;
}
