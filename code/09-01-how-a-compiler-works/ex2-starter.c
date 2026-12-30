#include <ctype.h>
#include <stddef.h>
#include <stdio.h>

enum { LONGEST = 32 };

static const char *next_token(const char *text, char token[LONGEST])
{
    /* your code here */
    return NULL;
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
