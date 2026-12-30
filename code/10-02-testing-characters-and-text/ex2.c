#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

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
    char a[] = "  dark grey \n";
    char b[] = "red";
    char c[] = " \t ";
    char d[] = "";

    assert(strcmp(trim(a), "dark grey") == 0);
    assert(strcmp(trim(b), "red") == 0);
    assert(strcmp(trim(c), "") == 0);
    assert(strcmp(trim(d), "") == 0);
    printf("All tests passed.\n");
    return 0;
}
