#include <stdio.h>

static long steps = 0;

/* Appends one letter to the text. */
static void add_letter(char *text, char letter)
{
    char *end = text;

    while (*end != '\0') {
        end++;
        steps++;
    }
    end[0] = letter;
    end[1] = '\0';
}

int main(void)
{
    static char text[1001] = "";

    for (int i = 0; i < 1000; i++) {
        add_letter(text, (char)('a' + i % 26));
    }
    printf("%.10s..., %s\n", text, steps <= 1000 ? "fast" : "slow");
    return 0;
}
