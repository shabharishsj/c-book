#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { LINE = 202, NAME = 64 };

static bool is_name_char(char c)
{
    return isalnum((unsigned char)c) || c == '_';
}

/* The next place at which name stands as a whole word, or NULL. */
static const char *find_word(const char *text, const char *start, const char *name)
{
    size_t length = strlen(name);
    const char *p = start;

    while ((p = strstr(p, name)) != NULL) {
        bool free_before = p == text || !is_name_char(p[-1]);

        if (free_before && !is_name_char(p[length])) {
            return p;
        }
        p++;
    }
    return NULL;
}

/* Does the first bracket enclose everything? */
static bool is_enclosed(const char *text)
{
    size_t length = strlen(text);
    int depth = 0;

    if (length < 2 || text[0] != '(') {
        return false;
    }
    for (size_t i = 0; i < length; i++) {
        if (text[i] == '(') {
            depth++;
        } else if (text[i] == ')') {
            depth--;
        }
        if (depth == 0) {
            return i == length - 1;
        }
    }
    return false;
}

/* Prints a comma before every problem except the first one. */
static void report(bool problem, const char *text, int *problems)
{
    if (problem) {
        printf("%s%s", *problems > 0 ? ", " : " ", text);
        (*problems)++;
    }
}

static void inspect(const char *name, const char *parameter, char *text)
{
    size_t length = strlen(text);
    bool semicolon = length > 0 && text[length - 1] == ';';
    bool naked = false;
    int uses = 0;
    int problems = 0;
    const char *p = text;

    if (semicolon) {
        text[length - 1] = '\0';
    }
    while ((p = find_word(text, p, parameter)) != NULL) {
        const char *after = p + strlen(parameter);

        if (p == text || p[-1] != '(' || *after != ')') {
            naked = true;
        }
        uses++;
        p = after;
    }

    printf("%s:", name);
    report(semicolon, "semicolon at the end", &problems);
    report(naked, "parameter without brackets", &problems);
    report(!is_enclosed(text), "no brackets around the whole", &problems);
    report(uses > 1, "used twice", &problems);
    printf("%s\n", problems == 0 ? " ok" : "");
}

int main(void)
{
    char line[LINE] = "";
    char name[NAME] = "";
    char parameter[NAME] = "";
    char text[LINE] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (sscanf(line, "#define %63[A-Za-z0-9_](%63[A-Za-z]) %201[^\n]",
                   name, parameter, text) == 3) {
            inspect(name, parameter, text);
        } else {
            printf("not a macro with one parameter\n");
        }
    }
    return 0;
}
