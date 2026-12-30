#include <stdio.h>

static long steps = 0;

/* Appends one letter at the end of a text. Returns the new end. */
static char *add_letter(char *end, char letter)
{
    steps++;
    end[0] = letter;
    end[1] = '\0';
    return end + 1;
}

int main(void)
{
    static char text[1001] = "";
    char *end = text;

    for (int i = 0; i < 1000; i++) {
        end = add_letter(end, (char)('a' + i % 26));
    }
    printf("%.10s..., %s\n", text, steps <= 1000 ? "fast" : "slow");
    return 0;
}
