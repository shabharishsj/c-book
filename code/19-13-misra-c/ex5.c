#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 100000 };

static bool is_word(char c)
{
    return isalnum((unsigned char)c) || c == '_';
}

/* Behind a comment, a text or a character constant that begins at p. If none
   begins there, p itself. */
static const char *skip(const char *p)
{
    if (p[0] == '/' && p[1] == '/') {
        return p + strcspn(p, "\n");
    }
    if (p[0] == '/' && p[1] == '*') {
        const char *end = strstr(p + 2, "*/");

        return end == NULL ? p + strlen(p) : end + 2;
    }
    if (*p == '"' || *p == '\'') {
        char quote = *p;

        for (p++; *p != '\0' && *p != quote; p++) {
            if (*p == '\\' && p[1] != '\0') {
                p++;                            /* the next character does not count */
            }
        }
        return *p == '\0' ? p : p + 1;
    }
    return p;
}

static bool is_forbidden(const char *word, size_t length)
{
    static const char *const words[] = {"goto", "malloc", "calloc", "realloc", "free",
                                        "atoi", "atol", "atof"};

    for (size_t i = 0; i < sizeof words / sizeof words[0]; i++) {
        if (strlen(words[i]) == length && strncmp(words[i], word, length) == 0) {
            return true;
        }
    }
    return false;
}

static bool is_octal(const char *number, size_t length)
{
    if (length < 2 || number[0] != '0' || strchr("xXbB", number[1]) != NULL) {
        return false;
    }
    for (size_t i = 1; i < length; i++) {
        if (strchr(".eE", number[i]) != NULL) {
            return false;
        }
    }
    return isdigit((unsigned char)number[1]);
}

int main(void)
{
    static char source[MOST + 2];
    size_t size = fread(source, 1, MOST + 1, stdin);
    const char *p = source;
    int line = 1;
    int violations = 0;

    if (size > MOST) {
        fprintf(stderr, "too long\n");
        return 2;
    }
    source[size] = '\0';
    while (*p != '\0') {
        const char *next = skip(p);

        if (next == p && is_word(*p)) {
            bool number = isdigit((unsigned char)*p);
            size_t length = 0;

            while (is_word(p[length]) || (number && p[length] == '.')) {
                length++;
            }
            if (number && is_octal(p, length)) {
                printf("line %d: octal %.*s\n", line, (int)length, p);
                violations++;
            } else if (!number && is_forbidden(p, length)) {
                printf("line %d: %.*s\n", line, (int)length, p);
                violations++;
            }
            next = p + length;
        } else if (next == p) {
            next++;
        }
        for (; p < next; p++) {
            line += *p == '\n';
        }
    }
    printf("%d violations\n", violations);
    return violations > 0;
}
