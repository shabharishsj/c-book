#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

/* Compares without regard to capital and small letters. */
static bool same_word(const char *a, const char *b)
{
    while (*a != '\0' && toupper((unsigned char)*a) == toupper((unsigned char)*b)) {
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

static bool ends_with(const char *text, const char *end)
{
    size_t length = strlen(text);
    size_t end_length = strlen(end);

    return length >= end_length
        && strcmp(text + length - end_length, end) == 0;
}

static bool is_true(const char *value)
{
    static const char *const no[] = {"0", "OFF", "NO", "FALSE", "N", ""};

    for (size_t i = 0; i < sizeof no / sizeof no[0]; i++) {
        if (same_word(value, no[i])) {
            return false;
        }
    }
    return !ends_with(value, "-NOTFOUND");
}

int main(void)
{
    const char *values[] = {"ON", "off", "No", "png-NOTFOUND"};

    for (int i = 0; i < 4; i++) {
        printf("%s: %s\n", values[i], is_true(values[i]) ? "true" : "false");
    }
    return 0;
}
