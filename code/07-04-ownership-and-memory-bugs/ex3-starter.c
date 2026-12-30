#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *greet(char *name)
{
    char *text = malloc(strlen("Good morning, !") + strlen(name));

    if (text == NULL) {
        return NULL;
    }
    strcpy(text, "Good morning, ");
    strcat(text, name);
    strcat(text, "!");
    free(name);
    return text;
}

int main(void)
{
    char *name = malloc(20);

    if (name == NULL) {
        return 1;
    }
    strcpy(name, "Ada");

    char *greeting = greet(name);

    if (greeting == NULL) {
        return 1;
    }
    printf("%s\n", greeting);
    free(name);
    return 0;
}
