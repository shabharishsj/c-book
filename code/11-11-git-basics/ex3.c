#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool ends_with(const char *text, const char *end)
{
    size_t length = strlen(text);
    size_t end_length = strlen(end);

    return length >= end_length
        && strcmp(text + length - end_length, end) == 0;
}

static bool matches(const char *pattern, const char *path)
{
    size_t length = strlen(pattern);

    if (length > 0 && pattern[length - 1] == '/') {
        return strncmp(path, pattern, length) == 0;
    }
    if (pattern[0] == '*') {
        return ends_with(path, pattern + 1);
    }

    const char *slash = strrchr(path, '/');
    const char *name = slash == NULL ? path : slash + 1;

    return strcmp(name, pattern) == 0;
}

static bool is_ignored(const char *path)
{
    static const char *const patterns[] = {"build/", "*.o", "notes.txt"};

    for (int i = 0; i < 3; i++) {
        if (matches(patterns[i], path)) {
            return true;
        }
    }
    return false;
}

int main(void)
{
    const char *paths[] = {"build/hello.o", "src/list.o", "src/list.c",
                           "builder.c", "sub/notes.txt", "mynotes.txt"};

    for (int i = 0; i < 6; i++) {
        printf("%s: %s\n", paths[i], is_ignored(paths[i]) ? "ignored" : "kept");
    }
    return 0;
}
