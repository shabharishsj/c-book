#include <ctype.h>
#include <stdio.h>
#include <string.h>

/* A piece of a text, without a '\0' at its end. */
struct piece {
    const char *start;
    int length;
};

static bool in_name(char c)
{
    return isalnum((unsigned char)c) || c == '_';
}

/* The next name at or behind *p. Moves *p behind it. Length 0 if there is none before ')'. */
static struct piece next_name(const char **p)
{
    while (**p == ' ' || **p == ',') {
        (*p)++;
    }

    struct piece name = {.start = *p};

    while (in_name(**p)) {
        (*p)++;
        name.length++;
    }
    return name;
}

/* The declaration that ends with this name. Length 0 if there is none. */
static struct piece find_declaration(const char *text, struct piece name)
{
    while (true) {
        text += strspn(text, " ");

        int length = (int)strcspn(text, ";");

        if (text[length] == '\0') {
            return (struct piece){};
        }

        int begin = length;

        while (begin > 0 && in_name(text[begin - 1])) {
            begin--;
        }
        if (length - begin == name.length
            && strncmp(text + begin, name.start, (size_t)name.length) == 0) {
            return (struct piece){.start = text, .length = length};
        }
        text += length + 1;
    }
}

static void translate(const char *line)
{
    const char *open = strchr(line, '(');
    const char *close = strchr(line, ')');

    if (open == nullptr || close == nullptr) {
        return;
    }

    const char *p = open + 1;
    int count = 0;

    printf("%.*s", (int)(p - line), line);
    for (auto name = next_name(&p); name.length > 0; name = next_name(&p)) {
        auto found = find_declaration(close + 1, name);

        printf("%s", count > 0 ? ", " : "");
        if (found.length > 0) {
            printf("%.*s", found.length, found.start);
        } else {
            printf("int %.*s", name.length, name.start);
        }
        count++;
    }
    printf("%s);\n", count == 0 ? "void" : "");
}

int main(void)
{
    char line[200] = {};

    while (fgets(line, sizeof line, stdin) != nullptr) {
        translate(line);
    }
    return 0;
}
