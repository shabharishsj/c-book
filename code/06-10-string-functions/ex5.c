#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool append(char *to, size_t size, size_t *used, const char *text, size_t length)
{
    if (length >= size - *used) {
        return false;
    }
    for (size_t i = 0; i < length; i++) {
        to[*used + i] = text[i];
    }
    *used += length;
    to[*used] = '\0';
    return true;
}

bool replace_all(char *to, size_t size, const char *from, const char *old, const char *new_text)
{
    size_t used = 0;
    size_t old_length = strlen(old);
    size_t new_length = strlen(new_text);
    bool ok = true;

    assert(size > 0 && old_length > 0);
    to[0] = '\0';

    const char *found = strstr(from, old);

    while (found != NULL && ok) {
        ok = append(to, size, &used, from, (size_t)(found - from))
             && append(to, size, &used, new_text, new_length);
        from = found + old_length;
        found = strstr(from, old);
    }
    ok = ok && append(to, size, &used, from, strlen(from));
    if (!ok) {
        to[0] = '\0';
    }
    return ok;
}

static bool gives(size_t size, const char *from, const char *old, const char *new_text,
                  const char *expected)
{
    char result[64] = "";

    assert(size <= sizeof result);
    return replace_all(result, size, from, old, new_text) && strcmp(result, expected) == 0;
}

int main(void)
{
    char line[64] = "";

    assert(gives(64, "hello", "x", "y", "hello"));
    assert(gives(64, "aXbXc", "X", "--", "a--b--c"));
    assert(gives(64, "XaX", "X", "", "a"));
    assert(gives(64, "aaa", "aa", "b", "ba"));
    assert(gives(4, "abc", "b", "B", "aBc"));
    assert(!gives(3, "abc", "b", "B", "aBc"));
    assert(gives(64, "", "x", "y", ""));

    if (replace_all(line, sizeof line, "the cat sat with a cat", "cat", "tiger")) {
        printf("%s\n", line);
    }
    return 0;
}
