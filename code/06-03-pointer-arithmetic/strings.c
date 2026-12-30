#include <stdio.h>

size_t text_length(const char *text)
{
    const char *p = text;

    while (*p != '\0') {
        p++;
    }
    return (size_t)(p - text);
}

const char *skip_spaces(const char *text)
{
    while (*text == ' ') {
        text++;
    }
    return text;
}

int main(void)
{
    const char *line = "   hello world";

    printf("%zu\n", text_length(line));
    printf("[%s]\n", skip_spaces(line));
    printf("[%s]\n", line + 9);
    return 0;
}
