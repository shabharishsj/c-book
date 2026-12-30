#include <stdio.h>

void underline(const char *text)
{
    while (*text != '\0') {
        printf("=");
        text++;
    }
    printf("\n");
}

int main(void)
{
    const char *title = "Report";

    printf("%s\n", title);
    underline(title);
    printf("%s\n", title);
    return 0;
}
