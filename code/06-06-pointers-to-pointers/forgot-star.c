#include <stdio.h>

void skip_spaces(const char **position)
{
    const char *p = *position;

    while (*p == ' ') {
        p++;
    }
}

int main(void)
{
    const char *text = "   hi";

    skip_spaces(&text);
    printf("[%s]\n", text);
    return 0;
}
