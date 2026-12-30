#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[] = "quit\r\n";    /* a line from a Windows file */

    line[strcspn(line, "\n")] = '\0';
    printf("%s\n", strcmp(line, "quit") == 0 ? "goodbye" : "unknown command");
    printf("%zu characters\n", strlen(line));
    return 0;
}
