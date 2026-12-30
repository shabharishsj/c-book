#include <ctype.h>
#include <stdio.h>
#include <string.h>

enum { FUNCTIONS = 20, NAME = 32, LINE = 202, RESULT = 4000 };

struct function {
    char name[NAME];
    char parameter;
    char body[LINE];
};

static struct function functions[FUNCTIONS];
static int function_count;

static void append(char *out, size_t size, const char *text, size_t length)
{
    size_t used = strlen(out);

    snprintf(out + used, size - used, "%.*s", (int)length, text);
}

static const struct function *find(const char *name, size_t length)
{
    for (int i = 0; i < function_count; i++) {
        if (strlen(functions[i].name) == length
            && strncmp(functions[i].name, name, length) == 0) {
            return &functions[i];
        }
    }
    return NULL;
}

/* text begins with '('. Hands back the number of characters up to the matching ')'. */
static size_t bracket_length(const char *text)
{
    int depth = 0;
    size_t i = 0;

    for (; text[i] != '\0'; i++) {
        if (text[i] == '(') {
            depth++;
        } else if (text[i] == ')') {
            depth--;
            if (depth == 0) {
                return i;
            }
        }
    }
    return i;
}

/* Puts the body into out, with (argument) in place of the parameter. */
static void insert_body(const struct function *f, const char *argument, char *out, size_t size)
{
    append(out, size, "(", 1);
    for (const char *p = f->body; *p != '\0'; p++) {
        if (*p == f->parameter) {
            append(out, size, "(", 1);
            append(out, size, argument, strlen(argument));
            append(out, size, ")", 1);
        } else {
            append(out, size, p, 1);
        }
    }
    append(out, size, ")", 1);
}

/* Appends the text to out, with all known functions inserted. */
static void expand(const char *text, char *out, size_t size)
{
    while (*text != '\0') {
        size_t length = 0;

        while (isalpha((unsigned char)text[length])) {
            length++;
        }
        if (length == 0) {
            append(out, size, text, 1);
            text++;
            continue;
        }
        if (text[length] != '(') {
            append(out, size, text, length);
            text += length;
            continue;
        }

        const struct function *f = find(text, length);
        const char *open = text + length;
        size_t inside = bracket_length(open);
        char argument[LINE] = "";
        char treated[RESULT] = "";

        append(argument, sizeof argument, open + 1, inside > 0 ? inside - 1 : 0);
        expand(argument, treated, sizeof treated);
        if (f != NULL) {
            insert_body(f, treated, out, size);
        } else {
            append(out, size, text, length + 1);
            append(out, size, treated, strlen(treated));
            append(out, size, ")", 1);
        }
        text = open + inside;
        if (*text == ')') {
            text++;
        }
    }
}

static void define(const char *line)
{
    struct function *f = &functions[function_count];

    if (function_count < FUNCTIONS
        && sscanf(line, "%31[a-z](%c) = %201[^\n]", f->name, &f->parameter, f->body) == 3) {
        function_count++;
    }
}

int main(void)
{
    char line[LINE] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        if (strchr(line, '=') != NULL) {
            define(line);
        } else {
            static char result[RESULT];

            result[0] = '\0';
            expand(line, result, sizeof result);
            printf("%s\n", result);
        }
    }
    return 0;
}
