#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool starts_with(const char *text, const char *start)
{
    return strncmp(text, start, strlen(start)) == 0;
}

static bool ends_with(const char *text, const char *end)
{
    size_t length = strlen(text);
    size_t end_length = strlen(end);

    return length >= end_length && strcmp(text + length - end_length, end) == 0;
}

static bool is_prototype(const char *line)
{
    return isalpha((unsigned char)line[0]) && strchr(line, '(') != NULL
        && ends_with(line, ";") && !starts_with(line, "typedef");
}

/* Prints the word in front of the first '('. */
static void print_name(const char *line)
{
    const char *end = strchr(line, '(');
    const char *start = end;

    while (start > line && (isalnum((unsigned char)start[-1]) || start[-1] == '_')) {
        start--;
    }
    printf("%.*s", (int)(end - start), start);
}

int main(void)
{
    char line[1000];
    bool inside = false;        /* in a comment that began with two stars */
    bool described = false;     /* such a comment has just ended */
    int functions = 0;
    int missing = 0;

    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        line[strcspn(line, "\n")] = '\0';
        if (line[0] == '\0') {
            continue;
        }
        if (is_prototype(line)) {
            functions++;
            if (!described) {
                missing++;
                printf("%d: ", number);
                print_name(line);
                printf("\n");
            }
        }
        if (starts_with(line, "/**")) {
            inside = true;
        }
        described = inside && ends_with(line, "*/");
        if (described) {
            inside = false;
        }
    }
    printf("%d of %d without a description\n", missing, functions);
    return missing == 0 ? 0 : 1;
}
