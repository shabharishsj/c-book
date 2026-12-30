#include <stdio.h>
#include <string.h>

enum { DEPTH = 100 };

/* The closing bracket for an opening one, or 0 for other characters. */
char partner(char open)
{
    switch (open) {
    case '(':
        return ')';
    case '[':
        return ']';
    case '{':
        return '}';
    default:
        return '\0';
    }
}

int main(void)
{
    char line[200] = "";
    char stack[DEPTH];
    int used = 0;

    if (fgets(line, sizeof line, stdin) == NULL) {
        return 1;
    }
    for (int i = 0; line[i] != '\0'; i++) {
        char c = line[i];

        if (partner(c) != '\0') {
            if (used == DEPTH) {
                printf("too deep\n");
                return 0;
            }
            stack[used] = c;
            used++;
        } else if (strchr(")]}", c) != NULL) {
            if (used == 0 || partner(stack[used - 1]) != c) {
                printf("wrong at %d\n", i + 1);
                return 0;
            }
            used--;
        }
    }
    printf("%s\n", used == 0 ? "ok" : "not closed");
    return 0;
}
