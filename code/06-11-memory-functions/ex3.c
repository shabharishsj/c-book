#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *text = "hello";
    char edge[40] = "";
    char line[40] = "";
    size_t length = strlen(text) + 2;

    edge[0] = '+';
    memset(edge + 1, '-', length);
    edge[length + 1] = '+';
    edge[length + 2] = '\0';

    memset(line, ' ', length + 2);
    line[0] = '|';
    line[length + 1] = '|';
    line[length + 2] = '\0';
    memcpy(line + 2, text, strlen(text));

    printf("%s\n%s\n%s\n", edge, line, edge);
    return 0;
}
