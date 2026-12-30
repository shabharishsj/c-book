#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool matches(const char *pattern, const char *path)
{
    size_t length = strlen(pattern);
    size_t path_length = strlen(path);

    if (pattern[length - 1] == '/') {
        return strncmp(path, pattern, length - 1) == 0;
    }
    if (pattern[0] == '*') {
        return strstr(path, pattern) != NULL;
    }
    return path_length >= length
        && strcmp(path + path_length - length, pattern) == 0;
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
