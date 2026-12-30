#include <stdio.h>
#include <string.h>

int main(void)
{
    char *line = "red;green";

    printf("start\n");
    printf("%s\n", strtok(line, ";"));
    return 0;
}
