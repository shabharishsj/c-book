#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *text = "hello";
    char line[40] = "";
    size_t length = strlen(text) + 2;

    line[0] = '+';
    memset(line + 1, length, '-');
    line[length] = '+';
    line[length + 1] = '\0';

    printf("%s\n", line);
    memset(line, ' ', length + 2);
    line[0] = '|';
    line[length + 1] = '|';
    memcpy(line + 2, text, sizeof text);
    printf("%s\n", line);
    return 0;
}
