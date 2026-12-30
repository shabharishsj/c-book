#include <ctype.h>
#include <stdio.h>

/* Skips white space, and reads digits. The first other character stays in the stream. */
static int read_number(FILE *in)
{
    int value = 0;
    int c = fgetc(in);

    while (c != EOF && isspace(c)) {
        c = fgetc(in);
    }
    while (c != EOF && isdigit(c)) {
        value = value * 10 + (c - '0');
        c = fgetc(in);
    }
    if (c != EOF) {
        ungetc(c, in);
    }
    return value;
}

int main(void)
{
    char word[32] = "";
    int number = read_number(stdin);

    while (scanf("%31s", word) == 1) {
        printf("%d of %s\n", number, word);
        number = read_number(stdin);
    }
    return 0;
}
