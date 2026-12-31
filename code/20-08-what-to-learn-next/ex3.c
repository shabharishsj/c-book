#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The caller frees the result. NULL if there is not enough memory. */
static char *reversed(const char *text)
{
    size_t length = strlen(text);
    char *result = malloc(length + 1);

    if (result == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < length; i++) {
        result[i] = text[length - 1 - i];
    }
    result[length] = '\0';
    return result;
}

int main(void)
{
    const char *names[] = {"Ada", "Grace", ""};
    size_t longest = 0;

    for (int i = 0; i < 3; i++) {
        char *r = reversed(names[i]);

        if (r == NULL) {
            return 1;
        }
        printf("%s\n", r);
        free(r);
        if (strlen(names[i]) > longest) {
            longest = strlen(names[i]);
        }
    }
    printf("3 names, the longest has %zu letters\n", longest);
    return 0;
}
