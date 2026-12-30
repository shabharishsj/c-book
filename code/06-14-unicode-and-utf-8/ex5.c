#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool is_continuation(char c)
{
    return ((unsigned char)c & 0xC0U) == 0x80U;
}

static void reverse_bytes(char *first, char *end)
{
    while (first < end) {
        char kept = *first;

        end--;
        *first = *end;
        *end = kept;
        first++;
    }
}

void reverse_text(char *text)
{
    reverse_bytes(text, text + strlen(text));

    while (*text != '\0') {
        char *end = text;

        while (is_continuation(*end)) {
            end++;
        }
        if (*end != '\0') {
            end++;    /* the first byte of the character, now at its end */
        }
        reverse_bytes(text, end);
        text = end;
    }
}

int main(void)
{
    char empty[] = "";
    char plain[] = "abc";
    char mixed[] = "né 李!";

    reverse_text(empty);
    assert(strcmp(empty, "") == 0);
    reverse_text(plain);
    assert(strcmp(plain, "cba") == 0);

    reverse_text(mixed);
    printf("%s\n", mixed);
    reverse_text(mixed);
    assert(strcmp(mixed, "né 李!") == 0);
    return 0;
}
