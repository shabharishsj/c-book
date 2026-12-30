#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool match(const char *pattern, const char *name, char *stem, size_t size)
{
    const char *percent = strchr(pattern, '%');

    if (percent == NULL) {
        return false;
    }

    size_t before = (size_t)(percent - pattern);
    size_t after = strlen(percent + 1);
    size_t length = strlen(name);

    if (length < before + after + 1) {
        return false;
    }
    if (strncmp(name, pattern, before) != 0
        || strcmp(name + length - after, percent + 1) != 0) {
        return false;
    }

    size_t stem_length = length - before - after;

    if (stem_length >= size) {
        return false;
    }
    memcpy(stem, name + before, stem_length);
    stem[stem_length] = '\0';
    return true;
}

static void show(const char *pattern, const char *name)
{
    char stem[40] = "";

    printf("%s with %s: %s\n", pattern, name,
           match(pattern, name, stem, sizeof stem) ? stem : "no");
}

int main(void)
{
    show("build/%.o", "build/main.o");
    show("build/%.o", "build/main.d");
    show("%.o", ".o");
    show("a%a", "a");
    show("lib%.a", "libshapes.a");
    return 0;
}
