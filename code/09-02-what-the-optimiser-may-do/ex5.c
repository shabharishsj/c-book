#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX = 100, LETTERS = 26 };
enum kind { KIND_READ, KIND_PRINT, KIND_ASSIGN };

struct operand {
    bool is_name;
    char name;
    long value;
};

struct line {
    enum kind kind;
    bool keep;
    char target;
    int operands;               /* 1 or 2 for an assignment */
    struct operand operand[2];
};

static bool parse_operand(const char *word, struct operand *o)
{
    char *end = NULL;

    if (islower((unsigned char)word[0]) && word[1] == '\0') {
        *o = (struct operand){.is_name = true, .name = word[0]};
        return true;
    }
    *o = (struct operand){.value = strtol(word, &end, 10)};
    return end != word && *end == '\0';
}

static bool parse_line(const char *text, struct line *l)
{
    char target[2] = "";
    char left[16] = "";
    char right[16] = "";

    *l = (struct line){0};
    if (sscanf(text, "read %1[a-z]", target) == 1) {
        l->kind = KIND_READ;
    } else if (sscanf(text, "print %1[a-z]", target) == 1) {
        l->kind = KIND_PRINT;
    } else {
        int found = sscanf(text, "%1[a-z] = %15s + %15s", target, left, right);

        if (found < 2) {
            return false;
        }
        l->kind = KIND_ASSIGN;
        l->operands = found - 1;
        if (!parse_operand(left, &l->operand[0])
            || (l->operands == 2 && !parse_operand(right, &l->operand[1]))) {
            return false;
        }
    }
    l->target = target[0];
    return true;
}

static void fold(struct line program[], int count)
{
    bool known[LETTERS] = {false};
    long value[LETTERS] = {0};

    for (int i = 0; i < count; i++) {
        struct line *l = &program[i];
        int t = l->target - 'a';
        bool all_numbers = true;

        if (l->kind == KIND_READ) {
            known[t] = false;
        }
        if (l->kind != KIND_ASSIGN) {
            continue;
        }
        for (int k = 0; k < l->operands; k++) {
            struct operand *o = &l->operand[k];

            if (o->is_name && known[o->name - 'a']) {
                *o = (struct operand){.value = value[o->name - 'a']};
            }
            all_numbers = all_numbers && !o->is_name;
        }
        if (all_numbers && l->operands == 2) {
            l->operand[0].value += l->operand[1].value;
            l->operands = 1;
        }
        known[t] = all_numbers;
        value[t] = l->operand[0].value;
    }
}

static void mark_needed(struct line program[], int count)
{
    bool needed[LETTERS] = {false};

    for (int i = count - 1; i >= 0; i--) {
        struct line *l = &program[i];
        int t = l->target - 'a';

        if (l->kind == KIND_PRINT) {
            l->keep = true;
            needed[t] = true;
            continue;
        }
        l->keep = l->kind == KIND_READ || needed[t];
        needed[t] = false;
        for (int k = 0; l->keep && k < l->operands; k++) {
            if (l->operand[k].is_name) {
                needed[l->operand[k].name - 'a'] = true;
            }
        }
    }
}

static void print_line(const struct line *l)
{
    if (l->kind != KIND_ASSIGN) {
        printf("%s %c\n", l->kind == KIND_READ ? "read" : "print", l->target);
        return;
    }
    printf("%c =", l->target);
    for (int k = 0; k < l->operands; k++) {
        printf("%s", k > 0 ? " + " : " ");
        if (l->operand[k].is_name) {
            printf("%c", l->operand[k].name);
        } else {
            printf("%ld", l->operand[k].value);
        }
    }
    printf("\n");
}

int main(void)
{
    static struct line program[MAX];
    char text[64] = "";
    int count = 0;

    while (count < MAX && fgets(text, sizeof text, stdin) != NULL) {
        if (!parse_line(text, &program[count])) {
            return 1;
        }
        count++;
    }
    fold(program, count);
    mark_needed(program, count);
    for (int i = 0; i < count; i++) {
        if (program[i].keep) {
            print_line(&program[i]);
        }
    }
    return 0;
}
