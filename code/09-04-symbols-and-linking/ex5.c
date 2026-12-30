#include <stdio.h>
#include <string.h>

enum { START = 100, NUMBERS = 100, SYMBOLS = 50, GAPS = 50, NAME = 32 };

struct symbol {
    char name[NAME];
    int address;
};

struct gap {
    char name[NAME];
    int place;                  /* index into code */
};

struct program {
    int code[NUMBERS];
    int size;
    int file_start;             /* index at which the current file begins */
    struct symbol symbols[SYMBOLS];
    int symbol_count;
    struct gap gaps[GAPS];
    int gap_count;
};

static void read_program(struct program *p)
{
    char word[NAME] = "";

    while (scanf("%31s", word) == 1) {
        if (strcmp(word, "file") == 0) {
            if (scanf("%31s", word) != 1) {
                return;
            }
            p->file_start = p->size;
        } else if (strcmp(word, "code") == 0) {
            int number = 0;

            while (p->size < NUMBERS && scanf("%d", &number) == 1) {
                p->code[p->size] = number;
                p->size++;
            }
        } else if (strcmp(word, "offers") == 0 && p->symbol_count < SYMBOLS) {
            struct symbol *s = &p->symbols[p->symbol_count];
            int place = 0;

            if (scanf("%31s %d", s->name, &place) != 2) {
                return;
            }
            s->address = START + p->file_start + place;
            p->symbol_count++;
        } else if (strcmp(word, "gap") == 0 && p->gap_count < GAPS) {
            struct gap *g = &p->gaps[p->gap_count];
            int place = 0;

            if (scanf("%d %31s", &place, g->name) != 2) {
                return;
            }
            g->place = p->file_start + place;
            p->gap_count++;
        }
    }
}

/* Hands back 0 if there is no such symbol. */
static int address_of(const struct program *p, const char *name)
{
    for (int i = 0; i < p->symbol_count; i++) {
        if (strcmp(p->symbols[i].name, name) == 0) {
            return p->symbols[i].address;
        }
    }
    return 0;
}

int main(void)
{
    static struct program p;

    read_program(&p);
    for (int i = 0; i < p.gap_count; i++) {
        int address = address_of(&p, p.gaps[i].name);

        if (address == 0) {
            printf("undefined reference to %s\n", p.gaps[i].name);
            return 1;
        }
        if (p.gaps[i].place >= 0 && p.gaps[i].place < p.size) {
            p.code[p.gaps[i].place] = address;
        }
    }

    for (int i = 0; i < p.symbol_count; i++) {
        printf("%s %d\n", p.symbols[i].name, p.symbols[i].address);
    }
    printf("code");
    for (int i = 0; i < p.size; i++) {
        printf(" %d", p.code[i]);
    }
    printf("\n");
    return 0;
}
