#include <ctype.h>
#include <stddef.h>
#include <stdio.h>

enum { LONGEST = 32 };

static const char *next_token(const char *text, char token[LONGEST])
{
    size_t length = 0;

    while (isspace((unsigned char)*text)) {
        text++;
    }
    if (*text == '\0') {
        return NULL;
    }
    if (isalnum((unsigned char)*text)) {
        while (isalnum((unsigned char)*text) && length < LONGEST - 1) {
            token[length] = *text;
            length++;
            text++;
        }
    } else {
        token[length] = *text;
        length++;
        text++;
    }
    token[length] = '\0';
    return text;
}

int main(void)
{
    const char *text = "total=count * 4+ (x2 -13);";
    char token[LONGEST] = "";

    while ((text = next_token(text, token)) != NULL) {
        printf("[%s] ", token);
    }
    printf("\n");
    return 0;
}
