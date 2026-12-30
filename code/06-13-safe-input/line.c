#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[80] = "";

    printf("Name: ");
    if (fgets(line, sizeof line, stdin) == NULL) {
        printf("No input.\n");
        return 1;
    }
    line[strcspn(line, "\n")] = '\0';
    printf("Hello, %s!\n", line);
    return 0;
}
