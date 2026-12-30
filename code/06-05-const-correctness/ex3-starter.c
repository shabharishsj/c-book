#include <stdio.h>

void underline(const char *const text)
{
    char *p = (char *)text;

    while (*p != '\0') {
        *p = '=';
        p++;
    }
    printf("%s\n", text);
}

int main(void)
{
    const char *title = "Report";

    printf("%s\n", title);
    underline(title);
    printf("%s\n", title);
    return 0;
}
