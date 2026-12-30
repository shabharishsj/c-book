#include <stdbool.h>
#include <stdio.h>

enum { MAX = 100, LETTERS = 26 };

struct line {
    bool is_print;
    bool keep;
    char name;
    int value;                  /* only for an assignment */
};

int main(void)
{
    struct line program[MAX] = {0};
    bool needed[LETTERS] = {false};
    char text[32] = "";
    int count = 0;

    while (count < MAX && fgets(text, sizeof text, stdin) != NULL) {
        struct line *l = &program[count];

        l->is_print = sscanf(text, "print %c", &l->name) == 1;
        if (!l->is_print && sscanf(text, "%c = %d", &l->name, &l->value) != 2) {
            return 1;
        }
        if (l->name < 'a' || l->name > 'z') {
            return 1;
        }
        count++;
    }

    for (int i = count - 1; i >= 0; i--) {
        int k = program[i].name - 'a';

        program[i].keep = program[i].is_print || needed[k];
        needed[k] = program[i].is_print;
    }

    for (int i = 0; i < count; i++) {
        if (program[i].keep && program[i].is_print) {
            printf("print %c\n", program[i].name);
        } else if (program[i].keep) {
            printf("%c = %d\n", program[i].name, program[i].value);
        }
    }
    return 0;
}
