#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *reversed(const char *text)
{
    size_t length = strlen(text);
    char *result = malloc(length);

    for (size_t i = length - 1; i >= 0 && i < length; i--) {
        result[length - i] = text[i];
    }
    return result;
}

int main(void)
{
    const char *names[] = {"Ada", "Grace", ""};
    size_t longest;

    for (int i = 0; i <= 3; i++) {
        char *r = reversed(names[i]);

        printf("%s\n", r);
        if (strlen(names[i]) > longest) {
            longest = strlen(names[i]);
        }
    }
    printf("3 names, the longest has %zu letters\n", longest);
    return 0;
}
