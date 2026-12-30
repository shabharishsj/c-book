#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { SYMBOLS = 200, NAME = 32 };

struct symbol {
    char name[NAME];
    char file[NAME];
    bool offered;
};

static struct symbol symbols[SYMBOLS];
static int count;

static const struct symbol *find_offer(const char *name)
{
    for (int i = 0; i < count; i++) {
        if (symbols[i].offered && strcmp(symbols[i].name, name) == 0) {
            return &symbols[i];
        }
    }
    return NULL;
}

int main(void)
{
    char what[8] = "";
    char name[NAME] = "";
    char file[NAME] = "?";
    int errors = 0;

    while (count < SYMBOLS && scanf("%7s %31s", what, name) == 2) {
        if (strcmp(what, "file") == 0) {
            strcpy(file, name);
        } else {
            struct symbol *s = &symbols[count];

            strcpy(s->name, name);
            strcpy(s->file, file);
            s->offered = strcmp(what, "offers") == 0;
            count++;
        }
    }

    for (int i = 0; i < count; i++) {
        const struct symbol *first = find_offer(symbols[i].name);

        if (symbols[i].offered && first != &symbols[i]) {
            printf("multiple definition of %s (%s, first in %s)\n",
                   symbols[i].name, symbols[i].file, first->file);
            errors++;
        }
    }
    for (int i = 0; i < count; i++) {
        if (!symbols[i].offered && find_offer(symbols[i].name) == NULL) {
            printf("undefined reference to %s (%s)\n", symbols[i].name, symbols[i].file);
            errors++;
        }
    }
    if (errors == 0) {
        printf("linked\n");
    }
    return errors == 0 ? 0 : 1;
}
