#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MACROS = 50, NAME_SIZE = 32, LINE_SIZE = 202 };

struct macro {
    char name[NAME_SIZE];
    char text[LINE_SIZE];
    bool defined;
    bool active;                /* is being replaced at the moment */
};

static struct macro macros[MACROS];
static int macro_count;

/* How long is the name at the beginning of the text? 0: there is none. */
static size_t name_length(const char *text)
{
    size_t n = 0;

    if (isdigit((unsigned char)text[0])) {
        return 0;
    }
    while (isalnum((unsigned char)text[n]) || text[n] == '_') {
        n++;
    }
    return n;
}

static struct macro *find(const char *name, size_t length)
{
    for (int i = 0; i < macro_count; i++) {
        if (strlen(macros[i].name) == length && strncmp(macros[i].name, name, length) == 0) {
            return &macros[i];
        }
    }
    return NULL;
}

static bool define(const char *line)
{
    size_t length = name_length(line);

    if (length == 0 || length >= NAME_SIZE) {
        return false;
    }

    struct macro *m = find(line, length);

    if (m == NULL) {
        if (macro_count == MACROS) {
            return false;
        }
        m = &macros[macro_count];
        macro_count++;
        memcpy(m->name, line, length);
        m->name[length] = '\0';
    }
    line += length;
    line += strspn(line, " ");
    snprintf(m->text, sizeof m->text, "%s", line);
    m->defined = true;
    return true;
}

static void expand(const char *text)
{
    while (*text != '\0') {
        size_t length = name_length(text);

        if (length > 0) {
            struct macro *m = find(text, length);

            if (m != NULL && m->defined && !m->active) {
                m->active = true;
                expand(m->text);
                m->active = false;
            } else {
                printf("%.*s", (int)length, text);
            }
            text += length;
        } else if (isdigit((unsigned char)*text)) {
            /* a number such as 10L: the letter in it is not a name */
            while (isalnum((unsigned char)*text) || *text == '_') {
                putchar(*text);
                text++;
            }
        } else {
            putchar(*text);
            text++;
        }
    }
}

int main(void)
{
    char line[LINE_SIZE] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        if (strncmp(line, "#define ", 8) == 0) {
            if (!define(line + 8)) {
                fprintf(stderr, "cannot define: %s\n", line);
                return 1;
            }
        } else if (strncmp(line, "#undef ", 7) == 0) {
            struct macro *m = find(line + 7, strlen(line + 7));

            if (m != NULL) {
                m->defined = false;
            }
        } else {
            expand(line);
            printf("\n");
        }
    }
    return 0;
}
