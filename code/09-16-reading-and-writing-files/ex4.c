#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { SETTINGS = 20, LENGTH = 32 };

struct setting {
    char name[LENGTH];
    char value[LENGTH];
};

static struct setting settings[SETTINGS];
static int setting_count;

static bool set(const char *name, const char *value)
{
    int i = 0;

    while (i < setting_count && strcmp(settings[i].name, name) != 0) {
        i++;
    }
    if (i == SETTINGS) {
        return false;
    }
    if (i == setting_count) {
        strcpy(settings[i].name, name);
        setting_count++;
    }
    strcpy(settings[i].value, value);
    return true;
}

/* Hands back the number of wrong lines. */
static int load(FILE *in)
{
    char line[200] = "";
    int number = 0;
    int errors = 0;

    while (fgets(line, sizeof line, in) != NULL) {
        char first = ' ';
        char name[LENGTH] = "";
        char value[LENGTH] = "";

        number++;
        if (sscanf(line, " %c", &first) != 1 || first == '#') {
            continue;
        }
        if (sscanf(line, " %31[^ =] = %31s", name, value) != 2) {
            fprintf(stderr, "line %d: expected name = value\n", number);
            errors++;
        } else if (!set(name, value)) {
            fprintf(stderr, "line %d: too many settings\n", number);
            errors++;
        }
    }
    return errors;
}

int main(void)
{
    int errors = load(stdin);

    if (ferror(stdin)) {
        perror("stdin");
        return 1;
    }
    for (int i = 0; i < setting_count; i++) {
        printf("%s: %s\n", settings[i].name, settings[i].value);
    }
    return errors == 0 ? 0 : 1;
}
