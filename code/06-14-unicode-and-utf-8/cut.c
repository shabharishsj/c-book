#include <stdbool.h>
#include <stdio.h>
#include <string.h>

bool is_continuation(char c)
{
    return ((unsigned char)c & 0xC0U) == 0x80U;
}

/* How many bytes of text fit into max bytes, without splitting a character? */
size_t fitting_bytes(const char *text, size_t max)
{
    size_t length = strlen(text);

    if (length <= max) {
        return length;
    }
    while (max > 0 && is_continuation(text[max])) {
        max--;
    }
    return max;
}

int main(void)
{
    const char *text = "Café au lait";

    for (size_t max = 3; max <= 6; max++) {
        size_t n = fitting_bytes(text, max);

        printf("at most %zu: %zu bytes [%.*s]\n", max, n, (int)n, text);
    }
    return 0;
}
