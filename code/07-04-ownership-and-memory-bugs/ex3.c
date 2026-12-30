#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The caller must free the result. */
char *greet(const char *name)
{
    char *text = malloc(strlen("Good morning, !") + strlen(name) + 1);

    if (text == NULL) {
        return NULL;
    }
    strcpy(text, "Good morning, ");
    strcat(text, name);
    strcat(text, "!");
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

    free(name);
    if (greeting == NULL) {
        return 1;
    }
    printf("%s\n", greeting);
    free(greeting);
    return 0;
}
