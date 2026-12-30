#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* A text of exactly two hexadecimal digits, such as "7F". */
static bool parse_byte(const char *text, uint8_t *byte)
{
    unsigned value = 0;

    if (strlen(text) != 2 || !isxdigit((unsigned char)text[0])
        || !isxdigit((unsigned char)text[1])
        || sscanf(text, "%2x", &value) != 1) {
        return false;
    }
    *byte = (uint8_t)value;
    return true;
}

static uint8_t checksum(const char *bytes)
{
    uint8_t sum = 0;

    for (size_t i = 0; bytes[i] != '\0'; i++) {
        sum = (uint8_t)(sum + (unsigned char)bytes[i]);
    }
    return sum;
}

static bool accept(const char *content, const char *expected)
{
    uint8_t wanted = 0;

    return parse_byte(expected, &wanted) && checksum(content) == wanted;
}

static void show(const char *name, const char *content, const char *expected)
{
    printf("%s: %s\n", name, accept(content, expected) ? "accepted" : "refused");
}

int main(void)
{
    show("good file", "library, version 1.2.0", "56");
    show("changed file", "library, version 1.2.1", "56");
    show("short text", "", "0");
    return 0;
}
