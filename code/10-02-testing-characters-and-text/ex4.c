#include <ctype.h>
#include <stdio.h>
#include <string.h>

enum { LINE_SIZE = 80 };

/* Removes white space at both ends. text is changed. */
static char *trim(char *text)
{
    while (isspace((unsigned char)*text)) {
        text++;
    }

    size_t length = strlen(text);

    while (length > 0 && isspace((unsigned char)text[length - 1])) {
        length--;
    }
    text[length] = '\0';
    return text;
}

int main(void)
{
    char line[LINE_SIZE] = "";

    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        line[strcspn(line, "\r\n")] = '\0';
        printf("%s\n", line);
        line[strcspn(line, "#")] = '\0';

        char *key = trim(line);

        if (key[0] == '\0') {
            continue;
        }

        char *equals = strchr(key, '=');

        if (equals == NULL || equals == key) {
            printf("line %d: no '='\n", number);
            continue;
        }
        *equals = '\0';
        printf("[%s] ", trim(key));
        printf("[%s]\n", trim(equals + 1));
    }
    return 0;
}
